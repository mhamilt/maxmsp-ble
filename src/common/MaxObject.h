#pragma once
#include <stdint.h>
#include <stddef.h>
#include <wchar.h>
#include <stdbool.h>
#include "max_pd.h"

#ifdef __cplusplus
extern "C" {
#endif
//------------------------------------------------------------------------------
//typedef void MacosBleCentralRef;
struct MaxBleCentral;
typedef struct _MaxExternalObject
{
    t_object x_obj;
    struct MaxBleCentral* bleCentral;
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
void onCharacteristicRead(MaxExternalObject* maxObjectPtr, const char* duuid, const char* suuid, const char* cuuid, uint8_t* byteArray, size_t numBytes);
///
void onNotificationRead(MaxExternalObject* maxObjectPtr, const char* duuid, const char* suuid, const char* cuuid, uint8_t* byteArray, size_t numBytes);
///
void outputFoundDeviceList(MaxExternalObject* maxObjectPtr, unsigned long index, const char* uuid, const char* name, int rssi);
///
void onDeviceConnectionStateChange(MaxExternalObject* maxObjectPtr, unsigned long index, const char* uuid, const char* name, bool connected);
///
void onRSSIRead(MaxExternalObject* maxObjectPtr, const char* uuid, int rssi);
//
void onCharacteristicDiscovery(MaxExternalObject* maxObjectPtr, const char* duuid, const char* suuid, const char* cuuid);


#ifdef __cplusplus
}
#endif