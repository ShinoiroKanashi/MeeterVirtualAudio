/*++

Module Name:

    LoopbackBuffer.h

Abstract:

    Thread-safe, pure-integer kernel-mode circular audio loopback buffer
    connecting Meeter.exe (via KSPROPSETID_MeeterLoopback IOCTL_KS_PROPERTY)
    directly to a virtual Capture endpoint (Meeter B1 or Meeter B2).

    Uses 32-bit signed stereo canonical frames with zero floating-point
    operations so it is safe to call at DISPATCH_LEVEL.

--*/

#ifndef _MEETER_LOOPBACK_BUFFER_H_
#define _MEETER_LOOPBACK_BUFFER_H_

// 16384 stereo frames = ~341 ms @ 48 kHz (128 KB non-paged memory per pipe)
#define MEETER_LOOPBACK_CAPACITY_FRAMES   16384
// Tight voice-chat latency bounds (trim drift if reader pauses briefly)
#define MEETER_LOOPBACK_MAX_LATENCY       4800    // 100 ms @ 48 kHz
#define MEETER_LOOPBACK_TRIM_TARGET       2400    // 50 ms @ 48 kHz
#define MEETER_LOOPBACK_START_MAX_FRAMES  1440    // 30 ms @ 48 kHz

class CMeeterLoopbackBuffer
{
private:
    KSPIN_LOCK  m_Lock;
    LONG*       m_Buffer;           // Interleaved stereo INT32 frames (2 * capacity)
    ULONG       m_CapacityFrames;
    ULONG       m_ReadIndex;
    ULONG       m_WriteIndex;
    ULONG       m_AvailableFrames;
    ULONG       m_WriteSampleRate;
    ULONGLONG   m_ReadPhaseFp32;    // 32.32 fixed-point phase for sample-rate mismatch
    BOOLEAN     m_WriterActive;
    BOOLEAN     m_ReaderPrimed;

public:
    CMeeterLoopbackBuffer();
    ~CMeeterLoopbackBuffer();

    NTSTATUS Init();
    VOID Cleanup();

    VOID NotifyWriterStopped();
    VOID NotifyReaderStopped();
    VOID GetStatus(
        _Out_ ULONG* CapacityFrames,
        _Out_ ULONG* AvailableFrames
    );

    NTSTATUS Write(
        _In_reads_bytes_(ByteCount) const BYTE* Src,
        _In_ ULONG ByteCount,
        _In_ ULONG SampleRate,
        _In_ USHORT Channels,
        _In_ USHORT BitsPerSample,
        _In_ BOOLEAN IsFloat
    );

    NTSTATUS Read(
        _Out_writes_bytes_(ByteCount) BYTE* Dst,
        _In_ ULONG ByteCount,
        _In_ ULONG SampleRate,
        _In_ USHORT Channels,
        _In_ USHORT BitsPerSample,
        _In_ BOOLEAN IsFloat
    );

private:
    static LONG DecodeSampleToInt32(
        _In_ const BYTE* Ptr,
        _In_ USHORT BitsPerSample
    );

    static VOID EncodeInt32ToSample(
        _In_ LONG Sample,
        _Out_ BYTE* Ptr,
        _In_ USHORT BitsPerSample
    );
};

#endif // _MEETER_LOOPBACK_BUFFER_H_
