/*++

Module Name:

    LoopbackBuffer.cpp

Abstract:

    Pure-integer kernel-mode circular audio loopback buffer implementation.

--*/

#include "definitions.h"
#include "LoopbackBuffer.h"

#define MEETER_LOOPBACK_POOLTAG 'BPLM'

#pragma code_seg("PAGE")
CMeeterLoopbackBuffer::CMeeterLoopbackBuffer()
    : m_Buffer(NULL),
      m_CapacityFrames(MEETER_LOOPBACK_CAPACITY_FRAMES),
      m_ReadIndex(0),
      m_WriteIndex(0),
      m_AvailableFrames(0),
      m_WriteSampleRate(48000),
      m_ReadPhaseFp32(0),
      m_WriterActive(FALSE),
      m_ReaderPrimed(FALSE)
{
    PAGED_CODE();
    KeInitializeSpinLock(&m_Lock);
}

#pragma code_seg("PAGE")
CMeeterLoopbackBuffer::~CMeeterLoopbackBuffer()
{
    PAGED_CODE();
    Cleanup();
}

#pragma code_seg("PAGE")
NTSTATUS CMeeterLoopbackBuffer::Init()
{
    PAGED_CODE();

    if (m_Buffer != NULL)
    {
        return STATUS_SUCCESS;
    }

    const SIZE_T allocBytes = (SIZE_T)m_CapacityFrames * 2 * sizeof(LONG);
    m_Buffer = (LONG*)ExAllocatePool2(POOL_FLAG_NON_PAGED, allocBytes, MEETER_LOOPBACK_POOLTAG);
    if (m_Buffer == NULL)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    RtlZeroMemory(m_Buffer, allocBytes);
    m_ReadIndex = 0;
    m_WriteIndex = 0;
    m_AvailableFrames = 0;
    m_WriteSampleRate = 48000;
    m_ReadPhaseFp32 = 0;
    m_WriterActive = FALSE;
    m_ReaderPrimed = FALSE;

    return STATUS_SUCCESS;
}

#pragma code_seg("PAGE")
VOID CMeeterLoopbackBuffer::Cleanup()
{
    PAGED_CODE();

    if (m_Buffer != NULL)
    {
        ExFreePoolWithTag(m_Buffer, MEETER_LOOPBACK_POOLTAG);
        m_Buffer = NULL;
    }

    m_ReadIndex = 0;
    m_WriteIndex = 0;
    m_AvailableFrames = 0;
    m_ReadPhaseFp32 = 0;
    m_WriterActive = FALSE;
    m_ReaderPrimed = FALSE;
}

#pragma code_seg()
VOID CMeeterLoopbackBuffer::NotifyWriterStopped()
{
    KIRQL oldIrql;
    KeAcquireSpinLock(&m_Lock, &oldIrql);
    m_WriterActive = FALSE;
    m_ReadIndex = 0;
    m_WriteIndex = 0;
    m_AvailableFrames = 0;
    m_ReadPhaseFp32 = 0;
    KeReleaseSpinLock(&m_Lock, oldIrql);
}

#pragma code_seg()
VOID CMeeterLoopbackBuffer::NotifyReaderStopped()
{
    KIRQL oldIrql;
    KeAcquireSpinLock(&m_Lock, &oldIrql);
    m_ReaderPrimed = FALSE;
    m_ReadPhaseFp32 = 0;
    KeReleaseSpinLock(&m_Lock, oldIrql);
}

#pragma code_seg()
VOID CMeeterLoopbackBuffer::GetStatus(
    _Out_ ULONG* CapacityFrames,
    _Out_ ULONG* AvailableFrames
)
{
    KIRQL oldIrql;
    KeAcquireSpinLock(&m_Lock, &oldIrql);
    if (CapacityFrames != NULL)
    {
        *CapacityFrames = m_CapacityFrames;
    }
    if (AvailableFrames != NULL)
    {
        *AvailableFrames = m_AvailableFrames;
    }
    KeReleaseSpinLock(&m_Lock, oldIrql);
}

#pragma code_seg()
__forceinline LONG CMeeterLoopbackBuffer::DecodeSampleToInt32(
    _In_ const BYTE* Ptr,
    _In_ USHORT BitsPerSample
)
{
    switch (BitsPerSample)
    {
    case 16:
    {
        SHORT s = (SHORT)((USHORT)Ptr[0] | ((USHORT)Ptr[1] << 8));
        return ((LONG)s) << 16;
    }
    case 24:
    {
        LONG v = ((LONG)Ptr[0]) | ((LONG)Ptr[1] << 8) | ((LONG)((signed char)Ptr[2]) << 16);
        return v << 8;
    }
    case 32:
    {
        return (LONG)(((ULONG)Ptr[0]) | ((ULONG)Ptr[1] << 8) | ((ULONG)Ptr[2] << 16) | ((ULONG)Ptr[3] << 24));
    }
    default:
        return 0;
    }
}

#pragma code_seg()
__forceinline VOID CMeeterLoopbackBuffer::EncodeInt32ToSample(
    _In_ LONG Sample,
    _Out_ BYTE* Ptr,
    _In_ USHORT BitsPerSample
)
{
    switch (BitsPerSample)
    {
    case 16:
    {
        SHORT s = (SHORT)(Sample >> 16);
        Ptr[0] = (BYTE)(s & 0xFF);
        Ptr[1] = (BYTE)((s >> 8) & 0xFF);
        break;
    }
    case 24:
    {
        LONG v = Sample >> 8;
        Ptr[0] = (BYTE)(v & 0xFF);
        Ptr[1] = (BYTE)((v >> 8) & 0xFF);
        Ptr[2] = (BYTE)((v >> 16) & 0xFF);
        break;
    }
    case 32:
    {
        ULONG u = (ULONG)Sample;
        Ptr[0] = (BYTE)(u & 0xFF);
        Ptr[1] = (BYTE)((u >> 8) & 0xFF);
        Ptr[2] = (BYTE)((u >> 16) & 0xFF);
        Ptr[3] = (BYTE)((u >> 24) & 0xFF);
        break;
    }
    default:
        break;
    }
}

#pragma code_seg()
NTSTATUS CMeeterLoopbackBuffer::Write(
    _In_reads_bytes_(ByteCount) const BYTE* Src,
    _In_ ULONG ByteCount,
    _In_ ULONG SampleRate,
    _In_ USHORT Channels,
    _In_ USHORT BitsPerSample,
    _In_ BOOLEAN IsFloat
)
{
    if (Src == NULL || ByteCount == 0 || m_Buffer == NULL)
    {
        return STATUS_SUCCESS;
    }

    if (IsFloat || Channels == 0 || (BitsPerSample != 16 && BitsPerSample != 24 && BitsPerSample != 32))
    {
        // Keep DPC 100% free of floating-point register usage.
        return STATUS_NOT_SUPPORTED;
    }

    const ULONG bytesPerSample = BitsPerSample / 8;
    const ULONG frameBytes = bytesPerSample * Channels;
    const ULONG frameCount = ByteCount / frameBytes;
    if (frameCount == 0)
    {
        return STATUS_SUCCESS;
    }

    KIRQL oldIrql;
    KeAcquireSpinLock(&m_Lock, &oldIrql);

    m_WriterActive = TRUE;
    if (SampleRate > 0)
    {
        m_WriteSampleRate = SampleRate;
    }

    for (ULONG f = 0; f < frameCount; ++f)
    {
        const BYTE* framePtr = Src + ((SIZE_T)f * frameBytes);
        LONG left = DecodeSampleToInt32(framePtr, BitsPerSample);
        LONG right = (Channels >= 2)
            ? DecodeSampleToInt32(framePtr + bytesPerSample, BitsPerSample)
            : left;

        const SIZE_T idx = (SIZE_T)m_WriteIndex * 2;
        m_Buffer[idx] = left;
        m_Buffer[idx + 1] = right;

        m_WriteIndex++;
        if (m_WriteIndex >= m_CapacityFrames)
        {
            m_WriteIndex = 0;
        }

        if (m_AvailableFrames < m_CapacityFrames)
        {
            m_AvailableFrames++;
        }
        else
        {
            // Ring full: overwrite oldest sample cleanly.
            m_ReadIndex++;
            if (m_ReadIndex >= m_CapacityFrames)
            {
                m_ReadIndex = 0;
            }
        }
    }

    // Clamp drift so latency never builds up if capture is idle or slower.
    if (m_AvailableFrames > MEETER_LOOPBACK_MAX_LATENCY)
    {
        ULONG drop = m_AvailableFrames - MEETER_LOOPBACK_TRIM_TARGET;
        m_ReadIndex = (m_ReadIndex + drop) % m_CapacityFrames;
        m_AvailableFrames = MEETER_LOOPBACK_TRIM_TARGET;
        m_ReadPhaseFp32 = 0;
    }

    KeReleaseSpinLock(&m_Lock, oldIrql);
    return STATUS_SUCCESS;
}

#pragma code_seg()
NTSTATUS CMeeterLoopbackBuffer::Read(
    _Out_writes_bytes_(ByteCount) BYTE* Dst,
    _In_ ULONG ByteCount,
    _In_ ULONG SampleRate,
    _In_ USHORT Channels,
    _In_ USHORT BitsPerSample,
    _In_ BOOLEAN IsFloat
)
{
    if (Dst == NULL || ByteCount == 0)
    {
        return STATUS_SUCCESS;
    }

    // Default to silence on unsupported formats or uninitialized buffer.
    if (m_Buffer == NULL || IsFloat || Channels == 0 || SampleRate == 0 ||
        (BitsPerSample != 16 && BitsPerSample != 24 && BitsPerSample != 32))
    {
        RtlZeroMemory(Dst, ByteCount);
        return STATUS_SUCCESS;
    }

    const ULONG bytesPerSample = BitsPerSample / 8;
    const ULONG frameBytes = bytesPerSample * Channels;
    const ULONG outFrames = ByteCount / frameBytes;
    if (outFrames == 0)
    {
        RtlZeroMemory(Dst, ByteCount);
        return STATUS_SUCCESS;
    }

    KIRQL oldIrql;
    KeAcquireSpinLock(&m_Lock, &oldIrql);

    if (!m_WriterActive || m_AvailableFrames == 0)
    {
        m_ReaderPrimed = FALSE;
        m_ReadPhaseFp32 = 0;
        KeReleaseSpinLock(&m_Lock, oldIrql);
        RtlZeroMemory(Dst, ByteCount);
        return STATUS_SUCCESS;
    }

    if (!m_ReaderPrimed)
    {
        // Trim any backlog accumulated before Capture opened so voice latency stays tight.
        if (m_AvailableFrames > MEETER_LOOPBACK_START_MAX_FRAMES)
        {
            ULONG drop = m_AvailableFrames - MEETER_LOOPBACK_START_MAX_FRAMES;
            m_ReadIndex = (m_ReadIndex + drop) % m_CapacityFrames;
            m_AvailableFrames = MEETER_LOOPBACK_START_MAX_FRAMES;
        }
        m_ReaderPrimed = TRUE;
        m_ReadPhaseFp32 = 0;
    }

    const ULONG srcRate = (m_WriteSampleRate > 0) ? m_WriteSampleRate : SampleRate;

    if (srcRate == SampleRate)
    {
        // Fast exact-rate path (typical 48 kHz -> 48 kHz or 44.1 kHz -> 44.1 kHz).
        ULONG framesToCopy = MIN(outFrames, m_AvailableFrames);
        for (ULONG f = 0; f < framesToCopy; ++f)
        {
            const SIZE_T srcIdx = (SIZE_T)m_ReadIndex * 2;
            LONG left = m_Buffer[srcIdx];
            LONG right = m_Buffer[srcIdx + 1];

            BYTE* outPtr = Dst + ((SIZE_T)f * frameBytes);
            if (Channels == 1)
            {
                LONG mono = (LONG)(((LONGLONG)left + (LONGLONG)right) >> 1);
                EncodeInt32ToSample(mono, outPtr, BitsPerSample);
            }
            else
            {
                EncodeInt32ToSample(left, outPtr, BitsPerSample);
                EncodeInt32ToSample(right, outPtr + bytesPerSample, BitsPerSample);
                for (USHORT ch = 2; ch < Channels; ++ch)
                {
                    EncodeInt32ToSample(0, outPtr + ((SIZE_T)ch * bytesPerSample), BitsPerSample);
                }
            }

            m_ReadIndex++;
            if (m_ReadIndex >= m_CapacityFrames)
            {
                m_ReadIndex = 0;
            }
        }
        m_AvailableFrames -= framesToCopy;

        KeReleaseSpinLock(&m_Lock, oldIrql);

        if (framesToCopy < outFrames)
        {
            const SIZE_T filledBytes = (SIZE_T)framesToCopy * frameBytes;
            RtlZeroMemory(Dst + filledBytes, ByteCount - filledBytes);
        }
        else if (((SIZE_T)outFrames * frameBytes) < ByteCount)
        {
            const SIZE_T filledBytes = (SIZE_T)outFrames * frameBytes;
            RtlZeroMemory(Dst + filledBytes, ByteCount - filledBytes);
        }
        return STATUS_SUCCESS;
    }
    else
    {
        // Pure-integer 32.32 fixed-point sample-rate conversion (e.g., 44.1 kHz <-> 48 kHz).
        const ULONGLONG stepFp32 = (((ULONGLONG)srcRate) << 32) / SampleRate;
        ULONG produced = 0;

        while (produced < outFrames && m_AvailableFrames > 0)
        {
            const ULONG idx0 = m_ReadIndex;
            const ULONG idx1 = (m_AvailableFrames > 1)
                ? ((m_ReadIndex + 1) % m_CapacityFrames)
                : idx0;

            const ULONG frac16 = (ULONG)((m_ReadPhaseFp32 >> 16) & 0xFFFF);
            const LONG l0 = m_Buffer[(SIZE_T)idx0 * 2];
            const LONG r0 = m_Buffer[(SIZE_T)idx0 * 2 + 1];
            const LONG l1 = m_Buffer[(SIZE_T)idx1 * 2];
            const LONG r1 = m_Buffer[(SIZE_T)idx1 * 2 + 1];

            const LONG left = l0 + (LONG)((((LONGLONG)l1 - (LONGLONG)l0) * frac16) >> 16);
            const LONG right = r0 + (LONG)((((LONGLONG)r1 - (LONGLONG)r0) * frac16) >> 16);

            BYTE* outPtr = Dst + ((SIZE_T)produced * frameBytes);
            if (Channels == 1)
            {
                LONG mono = (LONG)(((LONGLONG)left + (LONGLONG)right) >> 1);
                EncodeInt32ToSample(mono, outPtr, BitsPerSample);
            }
            else
            {
                EncodeInt32ToSample(left, outPtr, BitsPerSample);
                EncodeInt32ToSample(right, outPtr + bytesPerSample, BitsPerSample);
                for (USHORT ch = 2; ch < Channels; ++ch)
                {
                    EncodeInt32ToSample(0, outPtr + ((SIZE_T)ch * bytesPerSample), BitsPerSample);
                }
            }

            produced++;
            m_ReadPhaseFp32 += stepFp32;
            const ULONG advance = (ULONG)(m_ReadPhaseFp32 >> 32);
            m_ReadPhaseFp32 &= 0xFFFFFFFFULL;

            if (advance >= m_AvailableFrames)
            {
                m_ReadIndex = m_WriteIndex;
                m_AvailableFrames = 0;
            }
            else if (advance > 0)
            {
                m_ReadIndex = (m_ReadIndex + advance) % m_CapacityFrames;
                m_AvailableFrames -= advance;
            }
        }

        KeReleaseSpinLock(&m_Lock, oldIrql);

        const SIZE_T filledBytes = (SIZE_T)produced * frameBytes;
        if (filledBytes < ByteCount)
        {
            RtlZeroMemory(Dst + filledBytes, ByteCount - filledBytes);
        }
        return STATUS_SUCCESS;
    }
}
