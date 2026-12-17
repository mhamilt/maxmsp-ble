#include "../common/MaxBleCentral.h"
#include "WinBleCentral.hpp"

#include <memory>
#include <unordered_map>
#include <mutex>

static std::mutex centralMutex;

static std::unordered_map<MaxBleCentral*, std::shared_ptr<WinBleCentral>> centralObjects;

static std::shared_ptr<WinBleCentral> getCentral(MaxBleCentral* t)
{
    std::lock_guard<std::mutex> lock(centralMutex);

    auto it = centralObjects.find(t);

    if (it == centralObjects.end())
        return nullptr;

    return it->second;
}

MaxBleCentral* newBleCentralC(void)
{

    auto central = std::make_shared<WinBleCentral>();

    central->initialize();

    MaxBleCentral* rawPointer = central.get();

    {
        std::lock_guard<std::mutex> lock(centralMutex);
        centralObjects[rawPointer] = central;
    }

    return rawPointer;
    // return new WinBleCentral;
}

void bleCentralCRelease(MaxBleCentral* t)
{
std::shared_ptr<WinBleCentral> central;

    {
        std::lock_guard<std::mutex> lock(centralMutex);

        auto it = centralObjects.find(t);

        if (it == centralObjects.end())
            return;

        central = std::move(it->second);
        centralObjects.erase(it);
    }

    central->shutdown();
}

void bleCentralCScan(MaxBleCentral* t)
{
    if (auto central = getCentral(t))
    {
        central->setSniffing(false);
        central->scan();
    }
}

void bleCentralCStopScan(MaxBleCentral* t)
{
    if (auto central = getCentral(t))
        central->stop();
}


void bleCentralCSniffScan(MaxBleCentral* t)
{
    if (auto central = getCentral(t))
    {
        central->setSniffing(true);
        central->scan();
    }
}

void bleCentralCConnectToFoundDevice(MaxBleCentral* t, int deviceIndex)
{
    if (auto central = getCentral(t))
        central->connectToFoundDevice(deviceIndex);
}

void bleCentralCConnectToDeviceWithUUID(MaxBleCentral* t, const char* uuid)
{
    if (auto central = getCentral(t))
        central->connectToDeviceWithUUID(uuid);
}

void bleCentralCConnectToDeviceWithName(MaxBleCentral* t, const char* name)
{
    if (auto central = getCentral(t))
        central->connectToDeviceWithName(name);
}

void bleCentralCDisconnectFromFoundDevice(MaxBleCentral* t, int deviceIndex) {
    if (auto central = getCentral(t))
        central->disconnectFromFoundDevice(deviceIndex);
}

void bleCentralCDisconnectFromDeviceWithUUID(MaxBleCentral* t, const char* uuid) {
    if (auto central = getCentral(t))
        central->disconnectFromDeviceWithUUID(uuid);
}

void bleCentralCSetMaxObjRef(MaxBleCentral* t, MaxExternalObject* maxObjRef)
{
    if (auto central = getCentral(t))
        central->setMaxObjectRef(maxObjRef);
}

void bleCentralCGetDeviceList(MaxBleCentral* t)
{
    if (auto central = getCentral(t))
        central->getFoundDeviceList();
}

const char* bleCentralCGetDeviceUUID(MaxBleCentral* t, int deviceIndex)
{
    return "";
}
int bleCentralCGetNumberOfDevices(MaxBleCentral* t)
{
    return 0;
}


void bleCentralCClearDiscovered(MaxBleCentral* t)
{
    if (auto central = getCentral(t))
        central->clearDicoveredPeripherals();
}
void bleCentralCGetRssi(MaxBleCentral* t, int deviceIndex)
{
    if (auto central = getCentral(t))
        central->getRssiOfFoundDevice(deviceIndex);
}
void bleCentralCSetRSSISensitity(MaxBleCentral* t, int rssiLimit)
{
    if (auto central = getCentral(t))
        central->setRssiSensitivity(abs(rssiLimit));
}
void bleCentralCSetReporting(MaxBleCentral* t, bool shouldReport)
{
    if (auto central = getCentral(t))
        central->setReporting(shouldReport);
}

void bleCentralCShouldKeepDeviceAtIndexAlive(MaxBleCentral* t, int deviceIndex, bool shouldKeepAlive) 
{
    if (auto central = getCentral(t))
        central->setDeviceShouldKeepAlive(deviceIndex, shouldKeepAlive);
}
void bleCentralCReadCharacteristicWithDeviceUUID(MaxBleCentral* t, const char* duuid, const char* suuid, const char* cuuid) 
{
}
void bleCentralCReadCharacteristicWithDeviceAtIndex(MaxBleCentral* t, int deviceIndex, const char* suuid, const char* cuuid) 
{
    if (auto central = getCentral(t))
        central->getValueOfCharacteristicOfServiceOfDeviceAtIndex(cuuid, suuid, deviceIndex);
}
void bleCentralCReadAllCharacteristicWithDeviceUUID(MaxBleCentral* t, const char* duuid) 
{
    if (auto central = getCentral(t))
        central->connectToDeviceWithUUID(duuid);
}
void bleCentralCReadAllCharacteristicWithDeviceAtIndex(MaxBleCentral* t, int deviceIndex) 
{
}

void bleCentralCSubscribeToCharacteristic(MaxBleCentral* t, int deviceIndex, const char* suuid, const char* cuuid)
{
    if (auto central = getCentral(t))
        central->subscribeToCharacteristicOfServiceOfDeviceAtIndex(cuuid, suuid, deviceIndex);
}

void bleCentralCSubscribeToCharacteristicWithDeviceUUID(MaxBleCentral* t, const char* duuid, const char* suuid, const char* cuuid)
{

}


void bleCentralCUnsubscribeToCharacteristic(MaxBleCentral* t, int deviceIndex, const char* suuid, const char* cuuid)
{
    ((WinBleCentral*)t);
}

void bleCentralCUnsubscribeToCharacteristicWithDeviceUUID(MaxBleCentral* t, const char* duuid, const char* suuid, const char* cuuid)
{

}


void bleCentralCSetRSSIScanThreshold(MaxBleCentral* t, int rssiLimit)
{
    if (auto central = getCentral(t))
        central->setRssiSensitivity(abs(rssiLimit));
}
void bleCentralCSetIgnoreiPhone(MaxBleCentral* t, bool shouldIgnore)
{
    if (auto central = getCentral(t))
        central->setIgnoreiPhone(shouldIgnore);
}
void bleCentralCScanForServices(MaxBleCentral* t, t_atom* argv, long argc)
{
    if (auto central = getCentral(t))
        central->scanForService(argv, argc);
}

bool bleCentralCWriteToCharactaristic(MaxBleCentral* t, t_atom* argv, long argc)
{
    return false;
}


void bleCentralCBlacklistStalledDevices(MaxBleCentral* t)
{
    post("Not yet implemented");
}
