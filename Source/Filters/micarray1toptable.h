/*++

Module Name:

    micarray1toptable.h

Abstract:

    Topology descriptors for Meeter B1 and Meeter B2 virtual microphones.

--*/

#ifndef _VIRTUALAUDIODRIVER_MICARRAY1TOPTABLE_H_
#define _VIRTUALAUDIODRIVER_MICARRAY1TOPTABLE_H_

// {0963DF85-027F-4E5F-842A-762ED1396549}
DEFINE_GUID(MEETER_B1_MIC_CUSTOM_NAME,
    0x0963df85, 0x027f, 0x4e5f, 0x84, 0x2a, 0x76, 0x2e, 0xd1, 0x39, 0x65, 0x49);

// {726D7702-924E-4A90-9C24-D739F4B01BE9}
DEFINE_GUID(MEETER_B2_MIC_CUSTOM_NAME,
    0x726d7702, 0x924e, 0x4a90, 0x9c, 0x24, 0xd7, 0x39, 0xf4, 0xb0, 0x1b, 0xe9);

static
KSDATARANGE MicArray1TopoPinDataRangesBridge[] =
{
    {
        sizeof(KSDATARANGE),
        0,
        0,
        0,
        STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
        STATICGUIDOF(KSDATAFORMAT_SUBTYPE_ANALOG),
        STATICGUIDOF(KSDATAFORMAT_SPECIFIER_NONE)
    }
};

static
PKSDATARANGE MicArray1TopoPinDataRangePointersBridge[] =
{
    &MicArray1TopoPinDataRangesBridge[0]
};

static
PCPIN_DESCRIPTOR MicArray1TopoMiniportPins[] =
{
    // KSPIN_TOPO_MIC_ELEMENTS (B1)
    {
        0,
        0,
        0,
        NULL,
        {
            0,
            NULL,
            0,
            NULL,
            SIZEOF_ARRAY(MicArray1TopoPinDataRangePointersBridge),
            MicArray1TopoPinDataRangePointersBridge,
            KSPIN_DATAFLOW_IN,
            KSPIN_COMMUNICATION_NONE,
            &KSNODETYPE_MICROPHONE,
            &MEETER_B1_MIC_CUSTOM_NAME,
            0
        }
    },
    // KSPIN_TOPO_BRIDGE
    {
        0,
        0,
        0,
        NULL,
        {
            0,
            NULL,
            0,
            NULL,
            SIZEOF_ARRAY(MicArray1TopoPinDataRangePointersBridge),
            MicArray1TopoPinDataRangePointersBridge,
            KSPIN_DATAFLOW_OUT,
            KSPIN_COMMUNICATION_NONE,
            &KSCATEGORY_AUDIO,
            NULL,
            0
        }
    }
};

static
PCPIN_DESCRIPTOR MicArray2TopoMiniportPins[] =
{
    // KSPIN_TOPO_MIC_ELEMENTS (B2)
    {
        0,
        0,
        0,
        NULL,
        {
            0,
            NULL,
            0,
            NULL,
            SIZEOF_ARRAY(MicArray1TopoPinDataRangePointersBridge),
            MicArray1TopoPinDataRangePointersBridge,
            KSPIN_DATAFLOW_IN,
            KSPIN_COMMUNICATION_NONE,
            &KSNODETYPE_MICROPHONE,
            &MEETER_B2_MIC_CUSTOM_NAME,
            0
        }
    },
    // KSPIN_TOPO_BRIDGE
    {
        0,
        0,
        0,
        NULL,
        {
            0,
            NULL,
            0,
            NULL,
            SIZEOF_ARRAY(MicArray1TopoPinDataRangePointersBridge),
            MicArray1TopoPinDataRangePointersBridge,
            KSPIN_DATAFLOW_OUT,
            KSPIN_COMMUNICATION_NONE,
            &KSCATEGORY_AUDIO,
            NULL,
            0
        }
    }
};

static
PCPROPERTY_ITEM MicArray1PropertiesVolume[] =
{
    {
        &KSPROPSETID_Audio,
        KSPROPERTY_AUDIO_VOLUMELEVEL,
        KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_SET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopology
    }
};

DEFINE_PCAUTOMATION_TABLE_PROP(AutomationMicArray1Volume, MicArray1PropertiesVolume);

static
PCPROPERTY_ITEM MicArray1PropertiesMute[] =
{
    {
        &KSPROPSETID_Audio,
        KSPROPERTY_AUDIO_MUTE,
        KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_SET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopology
    }
};

DEFINE_PCAUTOMATION_TABLE_PROP(AutomationMicArray1Mute, MicArray1PropertiesMute);

static
PCNODE_DESCRIPTOR MicArray1TopologyNodes[] =
{
    {
        0,
        &AutomationMicArray1Volume,
        &KSNODETYPE_VOLUME,
        &KSAUDFNAME_MIC_VOLUME
    },
    {
        0,
        &AutomationMicArray1Mute,
        &KSNODETYPE_MUTE,
        &KSAUDFNAME_MIC_MUTE
    }
};

C_ASSERT(KSNODE_TOPO_VOLUME == 0);
C_ASSERT(KSNODE_TOPO_MUTE == 1);

static
PCCONNECTION_DESCRIPTOR MicArray1TopoMiniportConnections[] =
{
    { PCFILTER_NODE,      KSPIN_TOPO_MIC_ELEMENTS, KSNODE_TOPO_VOLUME, 1 },
    { KSNODE_TOPO_VOLUME, 0,                       KSNODE_TOPO_MUTE,   1 },
    { KSNODE_TOPO_MUTE,   0,                       PCFILTER_NODE,      KSPIN_TOPO_BRIDGE }
};

static
PCPROPERTY_ITEM MicArray1PropertiesTopoFilter[] =
{
    {
        &KSPROPSETID_Jack,
        KSPROPERTY_JACK_DESCRIPTION,
        KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopoFilter
    },
    {
        &KSPROPSETID_Jack,
        KSPROPERTY_JACK_DESCRIPTION2,
        KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopoFilter
    },
    {
        &KSPROPSETID_Audio,
        KSPROPERTY_AUDIO_MIC_ARRAY_GEOMETRY,
        KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopoFilter
    },
    {
        &KSPROPSETID_Audio,
        KSPROPERTY_AUDIO_MIC_SNR,
        KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopoFilter
    },
    {
        &KSPROPSETID_Audio,
        KSPROPERTY_AUDIO_MIC_SENSITIVITY2,
        KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopoFilter
    },
    {
        &KSPROPSETID_MeeterLoopback,
        KSPROPERTY_MEETER_WRITE_PCM,
        KSPROPERTY_TYPE_SET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopoFilter
    },
    {
        &KSPROPSETID_MeeterLoopback,
        KSPROPERTY_MEETER_STOP,
        KSPROPERTY_TYPE_SET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopoFilter
    },
    {
        &KSPROPSETID_MeeterLoopback,
        KSPROPERTY_MEETER_GET_STATUS,
        KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_MicArrayTopoFilter
    }
};

DEFINE_PCAUTOMATION_TABLE_PROP(AutomationMicArray1TopoFilter, MicArray1PropertiesTopoFilter);

static
PCFILTER_DESCRIPTOR MicArray1TopoMiniportFilterDescriptor =
{
    0,
    &AutomationMicArray1TopoFilter,
    sizeof(PCPIN_DESCRIPTOR),
    SIZEOF_ARRAY(MicArray1TopoMiniportPins),
    MicArray1TopoMiniportPins,
    sizeof(PCNODE_DESCRIPTOR),
    SIZEOF_ARRAY(MicArray1TopologyNodes),
    MicArray1TopologyNodes,
    SIZEOF_ARRAY(MicArray1TopoMiniportConnections),
    MicArray1TopoMiniportConnections,
    0,
    NULL
};

static
PCFILTER_DESCRIPTOR MicArray2TopoMiniportFilterDescriptor =
{
    0,
    &AutomationMicArray1TopoFilter,
    sizeof(PCPIN_DESCRIPTOR),
    SIZEOF_ARRAY(MicArray2TopoMiniportPins),
    MicArray2TopoMiniportPins,
    sizeof(PCNODE_DESCRIPTOR),
    SIZEOF_ARRAY(MicArray1TopologyNodes),
    MicArray1TopologyNodes,
    SIZEOF_ARRAY(MicArray1TopoMiniportConnections),
    MicArray1TopoMiniportConnections,
    0,
    NULL
};

#endif // _VIRTUALAUDIODRIVER_MICARRAY1TOPTABLE_H_
