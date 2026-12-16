#pragma once
#include <stdint.h>
#include <stddef.h>
#include <wchar.h>
#include <stdbool.h>
#include "ext.h"
#include "ext_obex.h"
#include "z_dsp.h"
#include "buffer.h"
//------------------------------------------------------------------------------
#ifdef _WIN32
    typedef wchar_t t_char;
#else
    typedef char t_char;
#endif
//------------------------------------------------------------------------------
typedef void MacosBleCentralRef;
typedef struct _MaxExternalObject
{
    t_pxobject x_obj;
    t_symbol*  x_arrayname;
    MacosBleCentralRef* bleCentral;
    void*   read_event_outlet1;
    void*   notify_event_outlet2;
    void*   device_status_outlet3;
    void*   device_discovery_outlet4;
    void*   characteristic_discovery_outlet5;
    size_t  maxListSize;
    t_atom* outputList;
    long listSize;
    char listAllocSuccess;
} MaxExternalObject;

///
void onCharacteristicRead(MaxExternalObject* maxObjectPtr, const t_char* duuid, const t_char* suuid, const t_char* cuuid, uint8_t* byteArray, size_t numBytes);
///
void onNotificationRead(MaxExternalObject* maxObjectPtr, const t_char* duuid, const t_char* suuid, const t_char* cuuid, uint8_t* byteArray, size_t numBytes);
///
void outputFoundDeviceList(MaxExternalObject* maxObjectPtr, unsigned long index, const t_char* uuid, const t_char* name, int rssi);
///
void onDeviceConnectionStateChange(MaxExternalObject* maxObjectPtr, unsigned long index, const t_char* uuid, const t_char* name, bool connected);
///
void onRSSIRead(MaxExternalObject* maxObjectPtr, const t_char* uuid, int rssi);
//
void onCharacteristicDiscovery(MaxExternalObject* maxObjectPtr, const t_char* duuid, const t_char* suuid, const t_char* cuuid);
