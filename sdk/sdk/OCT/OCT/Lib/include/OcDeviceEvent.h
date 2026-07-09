#pragma once

#include "OcDeviceLib.h"

class OC_DEVICELIB_API OcDeviceEvent
{
public:
    typedef enum
    {
        DeviceDestroyEvent = 0,
        ConnectEvent,
        StreamEvent,
        UnKnowEventType,
    }EventType;

    EventType GetEventType() const;
    virtual void OnDeviceEvent(OcDevice *Device, OcDeviceEvent* Event) = 0;

protected:
    friend class OcDeviceEventAdapter;
    EventType mEventType;
    OcDeviceEvent();
    virtual ~OcDeviceEvent();

};

class OC_DEVICELIB_API OcDeviceDestroyEvent : public OcDeviceEvent
{
public:

private:
    void OnDeviceEvent(OcDevice *Device, OcDeviceEvent* Event);
    friend class OcDeviceEventAdapter;
    OcDeviceDestroyEvent();
    virtual ~OcDeviceDestroyEvent();

};

class OC_DEVICELIB_API OcDeviceConnectEvent : public OcDeviceEvent
{
public:
    typedef enum
    {
        ConnectedEvent,
        DisConnectEvent,
        ConnectLostEvent,
        UnKnowConnectEventType
    }ConnectEventType;

    ConnectEventType GetConnectEventType() const;

private:
    void OnDeviceEvent(OcDevice *Device, OcDeviceEvent*);
    friend class OcDeviceEventAdapter;
    ConnectEventType mConnectEventType;
    OcDeviceConnectEvent();
    virtual ~OcDeviceConnectEvent();

};

class OC_DEVICELIB_API OcDeviceStreamEvent : public OcDeviceEvent
{
public:
    typedef enum
    {
        StreamOpenEvent,
        StreamCloseEvent,
        AcquisitionStop,
        UnKnowStreamEventType
    }StreamEventType;

    StreamEventType GetStreamEventType() const;
    size_t GetStreamChannelID() const;

private:
    void OnDeviceEvent(OcDevice *Device, OcDeviceEvent*);
    friend class OcDeviceEventAdapter;
    StreamEventType mStreamEventType;
    size_t mChannelID;
    OcDeviceStreamEvent();
    virtual ~OcDeviceStreamEvent();
};

