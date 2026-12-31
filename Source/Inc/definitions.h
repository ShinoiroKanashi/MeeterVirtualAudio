/*++

Module Name:

    definitions.h

Abstract:

    Common kernel definitions for MeeterVirtualAudio.

--*/

#ifndef _VIRTUALAUDIODRIVER_DEFINITIONS_H_
#define _VIRTUALAUDIODRIVER_DEFINITIONS_H_

#include <portcls.h>
#include <stdunk.h>
#include <ksdebug.h>
#include <ntintsafe.h>
#include <wdf.h>
#include <wdfminiport.h>
#include <Ntstrsafe.h>
#include "NewDelete.h"

//=============================================================================
// Defines
//=============================================================================

// Product Id (unique to MeeterVirtualAudio)
// {591DFB42-018E-4501-812F-51C858518D99}
#define STATIC_PID_VIRTUALAUDIODRIVER\
    0x591dfb42, 0x018e, 0x4501, 0x81, 0x2f, 0x51, 0xc8, 0x58, 0x51, 0x8d, 0x99
DEFINE_GUIDSTRUCT("591DFB42-018E-4501-812F-51C858518D99", PID_VIRTUALAUDIODRIVER);
#define PID_VIRTUALAUDIODRIVER DEFINE_GUIDNAMED(PID_VIRTUALAUDIODRIVER)

// Pool tag used for MeeterVirtualAudio allocations
#define VIRTUALAUDIODRIVER_POOLTAG  'AVTM'

// Debug module name
#define STR_MODULENAME              "MEETERVIRTUALAUDIO: "

// Debug utility macros
#define D_FUNC                      4
#define D_BLAB                      DEBUGLVL_BLAB
#define D_VERBOSE                   DEBUGLVL_VERBOSE
#define D_TERSE                     DEBUGLVL_TERSE
#define D_ERROR                     DEBUGLVL_ERROR
#define DPF                         _DbgPrintF
#define DPF_ENTER(x)                DPF(D_FUNC, x)

// Channel orientation
#define CHAN_LEFT                   0
#define CHAN_RIGHT                  1
#define CHAN_MASTER                 (-1)

// Dma Settings.
#define DMA_BUFFER_SIZE             0x16000

#define KSPROPERTY_TYPE_ALL         KSPROPERTY_TYPE_BASICSUPPORT | \
                                    KSPROPERTY_TYPE_GET | \
                                    KSPROPERTY_TYPE_SET

// Specific node numbers
#define DEV_SPECIFIC_VT_BOOL        9
#define DEV_SPECIFIC_VT_I4          10
#define DEV_SPECIFIC_VT_UI4         11

#define _100NS_PER_MILLISECOND      10000

// Default volume settings.
#define VOLUME_STEPPING_DELTA       0x8000
#define VOLUME_SIGNED_MAXIMUM       0x00000000
#define VOLUME_SIGNED_MINIMUM       (-96 * 0x10000)

// Default peak meter settings
#define PEAKMETER_STEPPING_DELTA    0x1000
#define PEAKMETER_SIGNED_MAXIMUM    LONG_MAX
#define PEAKMETER_SIGNED_MINIMUM    LONG_MIN

#define VALUE_NORMALIZE_P(v, step) \
    ((((v) + (step)/2) / (step)) * (step))

#define VALUE_NORMALIZE(v, step) \
    ((v) > 0 ? VALUE_NORMALIZE_P((v), (step)) : -(VALUE_NORMALIZE_P(-(v), (step))))

#define VALUE_NORMALIZE_IN_RANGE_EX(v, min, max, step) \
    ((v) > (max) ? (max) : \
     (v) < (min) ? (min) : \
     VALUE_NORMALIZE((v), (step)))

#define VOLUME_NORMALIZE_IN_RANGE(v) \
    VALUE_NORMALIZE_IN_RANGE_EX((v), VOLUME_SIGNED_MINIMUM, VOLUME_SIGNED_MAXIMUM, VOLUME_STEPPING_DELTA)

#define PEAKMETER_NORMALIZE_IN_RANGE(v) \
    VALUE_NORMALIZE_IN_RANGE_EX((v), PEAKMETER_SIGNED_MINIMUM, PEAKMETER_SIGNED_MAXIMUM, PEAKMETER_STEPPING_DELTA)

#define ALL_CHANNELS_ID             UINT32_MAX

#define VERIFY_PIN_INSTANCE_RESOURCES_AVAILABLE(status, allocated, max) \
    status = (allocated < max) ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES

#define ALLOCATE_PIN_INSTANCE_RESOURCES(allocated) \
    allocated++

#define FREE_PIN_INSTANCE_RESOURCES(allocated) \
    allocated--

//=============================================================================
// Typedefs
//=============================================================================

typedef enum {
    CONNECTIONTYPE_TOPOLOGY_OUTPUT = 0,
    CONNECTIONTYPE_WAVE_OUTPUT     = 1
} CONNECTIONTYPE;

typedef struct _PHYSICALCONNECTIONTABLE
{
    ULONG            ulTopology;
    ULONG            ulWave;
    CONNECTIONTYPE   eType;
} PHYSICALCONNECTIONTABLE, *PPHYSICALCONNECTIONTABLE;

struct IAdapterCommon;
typedef struct _PortClassDeviceContext
{
    ULONG_PTR m_pulReserved1[2];
    PDEVICE_OBJECT m_DoNotUsePhysicalDeviceObject;
    PVOID m_pvReserved2;
    PVOID m_pvReserved3;
    IAdapterCommon* m_pCommon;
    PVOID m_pvUnused1;
    PVOID m_pvUnused2;
} PortClassDeviceContext;

#define MajorTarget_to_Obj(ptr) \
    reinterpret_cast<CMiniportWaveRT*>(ptr)

#define MinorTarget_to_Obj(ptr) \
    static_cast<CMiniportWaveRTStream*>(reinterpret_cast<PMINIPORTWAVERTSTREAM>(ptr))

extern DWORD g_DoNotCreateDataFiles;
extern DWORD g_DisableToneGenerator;
extern UNICODE_STRING g_RegistryPath;

//=============================================================================
// Function prototypes
//=============================================================================

NTSTATUS PropertyHandler_Topology
(
    _In_  PPCPROPERTY_REQUEST PropertyRequest
);

NTSTATUS PropertyHandler_WaveFilter
(
    _In_ PPCPROPERTY_REQUEST PropertyRequest
);

NTSTATUS PropertyHandler_GenericPin
(
    _In_ PPCPROPERTY_REQUEST PropertyRequest
);

#include "common.h"
#include "kshelper.h"

#endif // _VIRTUALAUDIODRIVER_DEFINITIONS_H_
