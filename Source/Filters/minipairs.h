/*++

Module Name:

    minipairs.h

Abstract:

    Audio endpoint filter definitions for MeeterVirtualAudio (EXACTLY 4 endpoints):
      - 2 Render endpoints:
          1. Meeter Input      (WASAPI loopback source for Meeter)
          2. Meeter AUX Input  (WASAPI loopback source for Meeter AUX)
      - 2 Capture endpoints:
          3. Meeter B1         (reads kernel loopback pipe 0; fed via KSPROPSETID_MeeterLoopback)
          4. Meeter B2         (reads kernel loopback pipe 1; fed via KSPROPSETID_MeeterLoopback)

--*/

#ifndef _VIRTUALAUDIODRIVER_MINIPAIRS_H_
#define _VIRTUALAUDIODRIVER_MINIPAIRS_H_

#include "speakertopo.h"
#include "speakertoptable.h"
#include "speakerwavtable.h"

#include "micarraytopo.h"
#include "micarray1toptable.h"
#include "micarraywavtable.h"


NTSTATUS
CreateMiniportWaveRTVirtualAudioDriver
(
    _Out_       PUNKNOWN *,
    _In_        REFCLSID,
    _In_opt_    PUNKNOWN,
    _In_        POOL_FLAGS,
    _In_        PUNKNOWN,
    _In_opt_    PVOID,
    _In_        PENDPOINT_MINIPAIR
);

NTSTATUS
CreateMiniportTopologyVirtualAudioDriver
(
    _Out_       PUNKNOWN *,
    _In_        REFCLSID,
    _In_opt_    PUNKNOWN,
    _In_        POOL_FLAGS,
    _In_        PUNKNOWN,
    _In_opt_    PVOID,
    _In_        PENDPOINT_MINIPAIR
);

//
// Render miniports (2 virtual inputs only — NO B1/B2 Render endpoints!).
//
static
PHYSICALCONNECTIONTABLE SpeakerTopologyPhysicalConnections[] =
{
    {
        KSPIN_TOPO_WAVEOUT_SOURCE,
        KSPIN_WAVE_RENDER3_SOURCE,
        CONNECTIONTYPE_WAVE_OUTPUT
    }
};

static
ENDPOINT_MINIPAIR MeeterInputMiniports =
{
    eMeeterInputDevice,
    L"TopologyMeeterInput",
    NULL,
    CreateMiniportTopologyVirtualAudioDriver,
    &SpeakerTopoMiniportFilterDescriptor,
    0, NULL,
    L"WaveMeeterInput",
    NULL,
    CreateMiniportWaveRTVirtualAudioDriver,
    &SpeakerWaveMiniportFilterDescriptor,
    0,
    NULL,
    SPEAKER_DEVICE_MAX_CHANNELS,
    SpeakerPinDeviceFormatsAndModes,
    SIZEOF_ARRAY(SpeakerPinDeviceFormatsAndModes),
    SpeakerTopologyPhysicalConnections,
    SIZEOF_ARRAY(SpeakerTopologyPhysicalConnections),
    ENDPOINT_NO_FLAGS,
};

static
ENDPOINT_MINIPAIR MeeterAuxInputMiniports =
{
    eMeeterAuxInputDevice,
    L"TopologyMeeterAuxInput",
    NULL,
    CreateMiniportTopologyVirtualAudioDriver,
    &SpeakerTopoMiniportFilterDescriptor,
    0, NULL,
    L"WaveMeeterAuxInput",
    NULL,
    CreateMiniportWaveRTVirtualAudioDriver,
    &SpeakerWaveMiniportFilterDescriptor,
    0,
    NULL,
    SPEAKER_DEVICE_MAX_CHANNELS,
    SpeakerPinDeviceFormatsAndModes,
    SIZEOF_ARRAY(SpeakerPinDeviceFormatsAndModes),
    SpeakerTopologyPhysicalConnections,
    SIZEOF_ARRAY(SpeakerTopologyPhysicalConnections),
    ENDPOINT_NO_FLAGS,
};

//
// Capture miniports (B1 and B2 loopback microphones — fed directly via IOCTL_KS_PROPERTY).
//
static
PHYSICALCONNECTIONTABLE MicTopologyPhysicalConnections[] =
{
    {
        KSPIN_TOPO_BRIDGE,
        KSPIN_WAVE_BRIDGE,
        CONNECTIONTYPE_TOPOLOGY_OUTPUT
    }
};

static
ENDPOINT_MINIPAIR MeeterB1InMiniports =
{
    eMeeterB1InDevice,
    L"TopologyMeeterB1In",
    NULL,
    CreateMicArrayMiniportTopology,
    &MicArray1TopoMiniportFilterDescriptor,
    0, NULL,
    L"WaveMeeterB1In",
    NULL,
    CreateMiniportWaveRTVirtualAudioDriver,
    &MicArrayWaveMiniportFilterDescriptor,
    0,
    NULL,
    MICARRAY_DEVICE_MAX_CHANNELS,
    MicArrayPinDeviceFormatsAndModes,
    SIZEOF_ARRAY(MicArrayPinDeviceFormatsAndModes),
    MicTopologyPhysicalConnections,
    SIZEOF_ARRAY(MicTopologyPhysicalConnections),
    ENDPOINT_NO_FLAGS,
};

static
ENDPOINT_MINIPAIR MeeterB2InMiniports =
{
    eMeeterB2InDevice,
    L"TopologyMeeterB2In",
    NULL,
    CreateMicArrayMiniportTopology,
    &MicArray2TopoMiniportFilterDescriptor,
    0, NULL,
    L"WaveMeeterB2In",
    NULL,
    CreateMiniportWaveRTVirtualAudioDriver,
    &MicArrayWaveMiniportFilterDescriptor,
    0,
    NULL,
    MICARRAY_DEVICE_MAX_CHANNELS,
    MicArrayPinDeviceFormatsAndModes,
    SIZEOF_ARRAY(MicArrayPinDeviceFormatsAndModes),
    MicTopologyPhysicalConnections,
    SIZEOF_ARRAY(MicTopologyPhysicalConnections),
    ENDPOINT_NO_FLAGS,
};

//=============================================================================
// Render endpoint table (2 endpoints)
//=============================================================================
static
PENDPOINT_MINIPAIR g_RenderEndpoints[] =
{
    &MeeterInputMiniports,
    &MeeterAuxInputMiniports,
};

#define g_cRenderEndpoints  (SIZEOF_ARRAY(g_RenderEndpoints))

//=============================================================================
// Capture endpoint table (2 endpoints)
//=============================================================================
static
PENDPOINT_MINIPAIR g_CaptureEndpoints[] =
{
    &MeeterB1InMiniports,
    &MeeterB2InMiniports,
};

#define g_cCaptureEndpoints (SIZEOF_ARRAY(g_CaptureEndpoints))

//=============================================================================
// Total miniports = (2 render + 2 capture) * 2 (topology + wave) = 8
//=============================================================================
#define g_MaxMiniports      ((g_cRenderEndpoints + g_cCaptureEndpoints) * 2)

#endif // _VIRTUALAUDIODRIVER_MINIPAIRS_H_
