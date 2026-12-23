#pragma once

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Devices.Bluetooth.h>
#include <winrt/Windows.Devices.Bluetooth.Advertisement.h>
#include <winrt/Windows.Devices.Bluetooth.GenericAttributeProfile.h>

#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "../common/MaxObject.h"

namespace wf   = winrt::Windows::Foundation;
namespace wsys = winrt::Windows::System;
namespace ble  = winrt::Windows::Devices::Bluetooth;
namespace adv  = winrt::Windows::Devices::Bluetooth::Advertisement;
namespace gatt = winrt::Windows::Devices::Bluetooth::GenericAttributeProfile;

// All members of Device are touched only on the BLE queue
// (except address/id, which never change).
struct Device
{
    uint64_t address = 0;
    ble::BluetoothAddressType addressType{};
    std::string id, name = "<no name>";
    int rssi = 0;

    ble::BluetoothLEDevice device{ nullptr };
    gatt::GattSession session{ nullptr };
    winrt::event_token statusToken{};
    bool ready = false, discovering = false, keepAlive = true;
    unsigned generation = 0;   // bumped on disconnect to cancel stale work

    std::vector<gatt::GattDeviceService> services;
    std::map<std::string, gatt::GattCharacteristic> characteristics; // "service/char"
    std::map<std::string, winrt::event_token> subscriptions;
    std::vector<std::function<void()>> pending;
};
using DevicePtr = std::shared_ptr<Device>;

class WinBleCentral : public std::enable_shared_from_this<WinBleCentral>
{
public:
    WinBleCentral();
    void initialize();   // call once, after make_shared
    void shutdown();     // non-blocking; no Max calls after it returns

    void setMaxObjectRef(MaxExternalObject* obj);
    void scan(bool sniff);
    void scanForServices(std::vector<std::string> uuids);
    void stop();

    // An empty id or a null pointer from the lookups means "not found".
    std::string idAtIndex(int index);
    int numberOfDevices();

    void connect(std::string id);
    void connectByName(std::string name);
    void disconnect(std::string id);
    void clear();
    void listDevices();
    void getRssi(int index);

    void setRssiSensitivity(int v);
    void setReporting(bool v);
    void setIgnoreiPhone(bool v);
    void setKeepAlive(int index, bool keep);

    void read(std::string id, std::string service, std::string characteristic);
    void readAll(std::string id);
    void subscribe(std::string id, std::string service, std::string characteristic, bool on);
    void write(std::string id, std::string service, std::string characteristic,
               std::vector<uint8_t> data);

private:
    void run(std::function<void()> work);      // like dispatch_async
    auto onQueue() { return winrt::resume_foreground(queue); }
    void emit(std::function<void(MaxExternalObject*)> f);
    void log(std::string text, bool always = false);

    void startWatcher();
    void onAdvertisement(adv::BluetoothLEAdvertisementReceivedEventArgs const& args);
    DevicePtr find(std::string const& id);
    DevicePtr at(int index);
    int indexOf(DevicePtr const& d);

    void whenReady(DevicePtr d, std::function<void()> action);
    void withCharacteristic(std::string id, std::string service, std::string characteristic,
                            std::function<void(DevicePtr, gatt::GattCharacteristic)> action);
    void release(DevicePtr d, bool notify);

    winrt::fire_and_forget discover(DevicePtr d);
    winrt::fire_and_forget readValue(DevicePtr d, gatt::GattCharacteristic c);
    winrt::fire_and_forget setNotify(DevicePtr d, gatt::GattCharacteristic c, bool on);
    winrt::fire_and_forget writeValue(DevicePtr d, gatt::GattCharacteristic c,
                                      std::vector<uint8_t> data);

    wsys::DispatcherQueueController controller{ nullptr };
    wsys::DispatcherQueue queue{ nullptr };
    adv::BluetoothLEAdvertisementWatcher watcher{ nullptr };

    std::recursive_mutex outputMutex;          // guards maxObject
    MaxExternalObject* maxObject = nullptr;
    std::mutex listMutex;                      // guards the devices vector
    std::vector<DevicePtr> devices;

    // BLE queue only
    std::vector<winrt::guid> scanServices;
    bool sniffing = false, reporting = true, ignoreiPhone = false;
    int sensitivity = 127;
    std::atomic<bool> closed{ false };
};
