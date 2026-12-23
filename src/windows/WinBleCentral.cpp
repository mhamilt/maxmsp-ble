#include "pch.h"
#include "WinBleCentral.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>

using gatt::GattCommunicationStatus;
using Props = gatt::GattCharacteristicProperties;
using winrt::Windows::Storage::Streams::IBuffer;

namespace {

bool has(Props value, Props flag) { return (value & flag) == flag; }

std::string upper(std::string s)
{
    for (auto& c : s) c = (char) std::toupper((unsigned char) c);
    return s;
}

// Same style as CoreBluetooth: "180F" for short UUIDs, otherwise the full form
std::string toString(winrt::guid const& g)
{
    static const uint8_t base[8] = { 0x80,0x00,0x00,0x80,0x5F,0x9B,0x34,0xFB };
    char out[37];
    if (g.Data1 <= 0xFFFF && g.Data2 == 0 && g.Data3 == 0x1000
        && std::equal(base, base + 8, g.Data4))
        std::snprintf(out, sizeof(out), "%04X", (unsigned) g.Data1);
    else
        std::snprintf(out, sizeof(out),
            "%08X-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
            (unsigned) g.Data1, g.Data2, g.Data3, g.Data4[0], g.Data4[1], g.Data4[2],
            g.Data4[3], g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
    return out;
}

std::optional<winrt::guid> toGuid(std::string const& s)
{
    try {
        if (s.size() == 4 || s.size() == 8)
        {
            size_t used = 0;
            auto v = (uint32_t) std::stoul(s, &used, 16);
            if (used != s.size()) return std::nullopt;
            return ble::BluetoothUuidHelper::FromShortId(v);
        }
        if (s.size() == 36) return winrt::guid(s);
    }
    catch (std::exception const&) {}
    return std::nullopt;
}

std::string key(winrt::guid const& s, winrt::guid const& c)
{
    return toString(s) + "/" + toString(c);
}

std::vector<uint8_t> toBytes(IBuffer const& b)
{
    if (!b || b.Length() == 0) return {};
    return std::vector<uint8_t>(b.data(), b.data() + b.Length());
}

// Keys are "service/char"
std::pair<std::string, std::string> split(std::string const& k)
{
    auto slash = k.find('/');
    return { k.substr(0, slash), k.substr(slash + 1) };
}

} // namespace

//------------------------------------------------------------------------------
WinBleCentral::WinBleCentral()
{
    controller = wsys::DispatcherQueueController::CreateOnDedicatedThread();
    queue = controller.DispatcherQueue();
}

void WinBleCentral::run(std::function<void()> work)
{
    queue.TryEnqueue([self = shared_from_this(), work = std::move(work)]
    {
        try { work(); }
        catch (winrt::hresult_error const& e) { self->log("BLE: " + winrt::to_string(e.message()), true); }
    });
}

void WinBleCentral::emit(std::function<void(MaxExternalObject*)> f)
{
    std::lock_guard<std::recursive_mutex> lock(outputMutex);
    if (maxObject) f(maxObject);
}

void WinBleCentral::log(std::string text, bool always)
{
    if (reporting || always)
        emit([&](auto* o) { object_post((t_object*) o, "%s", text.c_str()); });
}

void WinBleCentral::setMaxObjectRef(MaxExternalObject* obj)
{
    std::lock_guard<std::recursive_mutex> lock(outputMutex);
    maxObject = obj;
}

void WinBleCentral::initialize() { run([this] { startWatcher(); }); }

void WinBleCentral::shutdown()
{
    if (closed.exchange(true)) return;
    setMaxObjectRef(nullptr);

    run([this]
    {
        if (watcher.Status() == adv::BluetoothLEAdvertisementWatcherStatus::Started)
            watcher.Stop();
        for (auto& d : devices) release(d, false);
        controller.ShutdownQueueAsync();
    });
}

//------------------------------------------------------------------------------
void WinBleCentral::startWatcher()
{
    watcher = adv::BluetoothLEAdvertisementWatcher();
    watcher.ScanningMode(adv::BluetoothLEScanningMode::Active);

    watcher.Received([weak = weak_from_this()](auto const&, auto const& args)
    {
        if (auto self = weak.lock())
            self->run([s = self.get(), args] { s->onAdvertisement(args); });
    });

    watcher.Stopped([weak = weak_from_this()](auto const&, auto const&)
    {
        if (auto self = weak.lock())
            self->run([s = self.get()] { s->log("Stopped scanning"); });
    });
}

void WinBleCentral::scan(bool sniff)
{
    run([this, sniff]
    {
        sniffing = sniff;
        if (!sniff) scanServices.clear();
        if (watcher.Status() != adv::BluetoothLEAdvertisementWatcherStatus::Started)
        {
            watcher.Start();
            log("Start scanning");
        }
    });
}

void WinBleCentral::scanForServices(std::vector<std::string> uuids)
{
    run([this, uuids = std::move(uuids)]
    {
        for (auto const& u : uuids)
        {
            if (auto g = toGuid(u)) scanServices.push_back(*g);
            else log(u + " is not a valid UUID", true);
        }
        if (scanServices.empty()) return log("No valid service to scan for", true);
        if (watcher.Status() != adv::BluetoothLEAdvertisementWatcherStatus::Started)
            watcher.Start();
    });
}

void WinBleCentral::stop()
{
    run([this] { sniffing = false; watcher.Stop(); });
}

void WinBleCentral::onAdvertisement(adv::BluetoothLEAdvertisementReceivedEventArgs const& args)
{
    if (closed) return;

    auto advert = args.Advertisement();
    int rssi = args.RawSignalStrengthInDBm();
    std::string name = winrt::to_string(advert.LocalName());
    char id[13];
    std::snprintf(id, sizeof(id), "%012llX", (unsigned long long) args.BluetoothAddress());

    // Known devices: refresh RSSI and pick up names from scan responses
    auto known = find(id);
    if (known && !sniffing)
    {
        known->rssi = rssi;
        if (!name.empty()) known->name = name;
        return;
    }

    if (!scanServices.empty())
    {
        bool match = false;
        for (auto const& u : advert.ServiceUuids())
            match |= std::find(scanServices.begin(), scanServices.end(), u) != scanServices.end();
        if (!match) return;
    }

    if (name.empty()) name = "<no name>";

    if (sniffing)
    {
        log("Name: " + name + ", UUID: " + id + ", RSSI: " + std::to_string(rssi));
        emit([&](auto* o)
        {
            atom_setsym (o->outputList + 0, gensym(id));
            atom_setsym (o->outputList + 1, gensym(name.c_str()));
            atom_setlong(o->outputList + 2, rssi);
            outlet_list(o->device_discovery_outlet4, 0L, 3, o->outputList);
        });
        return;
    }

    if (rssi >= 0 || -rssi >= std::abs(sensitivity)) return;

    if (ignoreiPhone)
        for (auto const& m : advert.ManufacturerData())
            if (m.CompanyId() == 0x004C) return;   // Apple

    auto d = std::make_shared<Device>();
    d->address = args.BluetoothAddress();
    d->addressType = args.BluetoothAddressType();
    d->id = id;
    d->name = name;
    d->rssi = rssi;

    int index;
    {
        std::lock_guard<std::mutex> lock(listMutex);
        index = (int) devices.size();
        devices.push_back(d);
    }

    log("Index: " + std::to_string(index) + ", Name: " + d->name + ", UUID: " + d->id
        + ", RSSI: " + std::to_string(rssi));
    emit([&](auto* o) { outputFoundDeviceList(o, index, d->id.c_str(), d->name.c_str(), rssi); });
}

//------------------------------------------------------------------------------
DevicePtr WinBleCentral::find(std::string const& id)
{
    auto wanted = upper(id);
    for (auto& d : devices)
        if (d->id == wanted) return d;
    return nullptr;
}

DevicePtr WinBleCentral::at(int i)
{
    if (i < 0 || i >= (int) devices.size()) return nullptr;
    return devices[i];
}

int WinBleCentral::indexOf(DevicePtr const& d)
{
    return (int) (std::find(devices.begin(), devices.end(), d) - devices.begin());
}

std::string WinBleCentral::idAtIndex(int i)
{
    std::lock_guard<std::mutex> lock(listMutex);
    auto d = at(i);
    return d ? d->id : std::string();
}

int WinBleCentral::numberOfDevices()
{
    std::lock_guard<std::mutex> lock(listMutex);
    return (int) devices.size();
}

//------------------------------------------------------------------------------
// Equivalent of enqueueCallback:
void WinBleCentral::whenReady(DevicePtr d, std::function<void()> action)
{
    if (d->ready) return action();
    d->pending.push_back(std::move(action));
    if (!d->discovering)
    {
        d->discovering = true;
        discover(d);
    }
}

winrt::fire_and_forget WinBleCentral::discover(DevicePtr d)
{
    auto self = shared_from_this();
    auto generation = d->generation;
    auto stale = [&] { return closed || d->generation != generation; };

    try {
        auto device = co_await ble::BluetoothLEDevice::FromBluetoothAddressAsync(d->address, d->addressType);
        if (!co_await onQueue() || stale()) co_return;
        if (!device) throw winrt::hresult_error(winrt::hresult{ static_cast<int32_t>(0x80004005u) }, L"Device not available");
        d->device = device;

        auto session = co_await gatt::GattSession::FromDeviceIdAsync(device.BluetoothDeviceId());
        if (!co_await onQueue() || stale()) co_return;
        session.MaintainConnection(d->keepAlive);
        d->session = session;

        auto found = co_await device.GetGattServicesAsync(ble::BluetoothCacheMode::Uncached);
        if (!co_await onQueue() || stale()) co_return;
        if (found.Status() != GattCommunicationStatus::Success)
            throw winrt::hresult_error(winrt::hresult{ static_cast<int32_t>(0x80004005u) }, L"Service discovery failed");

        d->statusToken = device.ConnectionStatusChanged(
            [weak = weak_from_this(), dev = std::weak_ptr<Device>(d)](auto const& sender, auto const&)
        {
            if (sender.ConnectionStatus() != ble::BluetoothConnectionStatus::Disconnected) return;
            if (auto s = weak.lock())
                s->run([p = s.get(), dev] { if (auto d = dev.lock()) p->release(d, true); });
        });

        log("Connected to " + d->name);
        emit([&](auto* o) { onDeviceConnectionStateChange(o, indexOf(d), d->id.c_str(), d->name.c_str(), true); });

        for (auto const& service : found.Services())
        {
            d->services.push_back(service);
            auto chars = co_await service.GetCharacteristicsAsync(ble::BluetoothCacheMode::Uncached);
            if (!co_await onQueue() || stale()) co_return;
            if (chars.Status() != GattCommunicationStatus::Success) continue;  // some system services are locked

            for (auto const& c : chars.Characteristics())
            {
                auto s = toString(service.Uuid()), u = toString(c.Uuid());
                d->characteristics.insert_or_assign(s + "/" + u, c);
                log("Device: " + d->id + " Service: " + s + " Char: " + u);
                emit([&](auto* o) { onCharacteristicDiscovery(o, d->id.c_str(), s.c_str(), u.c_str()); });
            }
        }

        d->ready = true;
        d->discovering = false;
        auto actions = std::move(d->pending);
        d->pending.clear();
        for (auto& action : actions) action();
    }
    catch (winrt::hresult_error const& e) {
        auto message = winrt::to_string(e.message());
        run([this, d, generation, message]
        {
            if (d->generation != generation) return;
            log("Failed to connect to " + d->id + ": " + message, true);
            release(d, true);
        });
    }
}

void WinBleCentral::release(DevicePtr d, bool notify)
{
    bool wasActive = d->ready || d->discovering;
    ++d->generation;
    d->ready = d->discovering = false;
    d->pending.clear();

    try {
        for (auto& [k, token] : d->subscriptions)
        {
            auto it = d->characteristics.find(k);
            if (it != d->characteristics.end()) it->second.ValueChanged(token);
        }
        if (d->device && d->statusToken) d->device.ConnectionStatusChanged(d->statusToken);
        for (auto& s : d->services) s.Close();
        if (d->session) { d->session.MaintainConnection(false); d->session.Close(); }
        if (d->device) d->device.Close();
    }
    catch (winrt::hresult_error const&) {}

    d->subscriptions.clear();
    d->characteristics.clear();
    d->services.clear();
    d->statusToken = {};
    d->session = nullptr;
    d->device = nullptr;

    if (notify && wasActive)
        emit([&](auto* o) { onDeviceConnectionStateChange(o, indexOf(d), d->id.c_str(), d->name.c_str(), false); });
}

//------------------------------------------------------------------------------
void WinBleCentral::connect(std::string id)
{
    run([this, id]
    {
        if (auto d = find(id)) whenReady(d, [] {});
        else log("Device " + id + " not found", true);
    });
}

void WinBleCentral::connectByName(std::string name)
{
    run([this, name]
    {
        for (auto& d : devices)
            if (d->name == name) return whenReady(d, [] {});
        log("Device with name " + name + " not found", true);
    });
}

void WinBleCentral::disconnect(std::string id)
{
    run([this, id]
    {
        if (auto d = find(id)) release(d, true);
        else log("Device " + id + " not found", true);
    });
}

void WinBleCentral::clear()
{
    run([this]
    {
        for (auto& d : devices) release(d, false);
        scanServices.clear();
        std::lock_guard<std::mutex> lock(listMutex);
        devices.clear();
    });
}

void WinBleCentral::listDevices()
{
    run([this]
    {
        for (int i = 0; i < (int) devices.size(); ++i)
        {
            auto& d = devices[i];
            log(std::to_string(i) + ", UUID: " + d->id + ", name: " + d->name
                + ", RSSI: " + std::to_string(d->rssi));
            emit([&](auto* o) { outputFoundDeviceList(o, i, d->id.c_str(), d->name.c_str(), d->rssi); });
        }
    });
}

// Windows can't poll a live link's RSSI: this is the last advertised value
void WinBleCentral::getRssi(int index)
{
    run([this, index]
    {
        if (auto d = at(index))
            emit([&](auto* o) { onRSSIRead(o, d->id.c_str(), d->rssi); });
    });
}

void WinBleCentral::setRssiSensitivity(int v) { run([this, v] { sensitivity = v; }); }
void WinBleCentral::setReporting(bool v)      { run([this, v] { reporting = v; }); }
void WinBleCentral::setIgnoreiPhone(bool v)   { run([this, v] { ignoreiPhone = v; }); }

void WinBleCentral::setKeepAlive(int index, bool keep)
{
    run([this, index, keep]
    {
        if (auto d = at(index))
        {
            d->keepAlive = keep;
            if (d->session) d->session.MaintainConnection(keep);
        }
    });
}

//------------------------------------------------------------------------------
void WinBleCentral::withCharacteristic(std::string id, std::string service, std::string characteristic,
    std::function<void(DevicePtr, gatt::GattCharacteristic)> action)
{
    run([=, this]
    {
        auto d = find(id);
        auto s = toGuid(service), c = toGuid(characteristic);
        if (!d) return log("Device " + id + " not found", true);
        if (!s || !c) return log("Invalid service or characteristic UUID", true);

        auto k = key(*s, *c);
        std::weak_ptr<Device> weak = d;   // avoid a cycle through d->pending
        whenReady(d, [this, weak, k, action]
        {
            auto d = weak.lock();
            if (!d) return;
            auto it = d->characteristics.find(k);
            if (it != d->characteristics.end()) action(d, it->second);
            else log("Characteristic " + k + " not found", true);
        });
    });
}

void WinBleCentral::read(std::string id, std::string service, std::string characteristic)
{
    withCharacteristic(id, service, characteristic, [this](auto d, auto c) { readValue(d, c); });
}

void WinBleCentral::readAll(std::string id)
{
    run([this, id]
    {
        auto d = find(id);
        if (!d) return log("Device " + id + " not found", true);
        std::weak_ptr<Device> weak = d;
        whenReady(d, [this, weak]
        {
                //auto d = weak.lock();
                //if (!d) return;
                //for (auto const& entry : d->characteristics)
                //{
                //    auto c = entry.second;
                //    if (has(c.CharacteristicProperties(), Props::Read))
                //        readValue(d,c );
                //}
            //if (auto d = weak.lock())
            //    for (auto& [k, c] : d->characteristics)
            //        if (has(c.CharacteristicProperties(), Props::Read)) readValue(d, c);
        });
    });
}

void WinBleCentral::subscribe(std::string id, std::string service, std::string characteristic, bool on)
{
    withCharacteristic(id, service, characteristic, [this, on](auto d, auto c) { setNotify(d, c, on); });
}

void WinBleCentral::write(std::string id, std::string service, std::string characteristic,
                          std::vector<uint8_t> data)
{
    withCharacteristic(id, service, characteristic,
        [this, data](auto d, auto c) { writeValue(d, c, data); });
}

winrt::fire_and_forget WinBleCentral::readValue(DevicePtr d, gatt::GattCharacteristic c)
{
    auto self = shared_from_this();
    try {
        auto s = toString(c.Service().Uuid()), u = toString(c.Uuid());
        auto result = co_await c.ReadValueAsync(ble::BluetoothCacheMode::Uncached);
        if (!co_await onQueue() || closed) co_return;
        if (result.Status() != GattCommunicationStatus::Success)
        {
            log("Failed to read " + u, true);
            co_return;
        }
        auto bytes = toBytes(result.Value());
        emit([&](auto* o) { onCharacteristicRead(o, d->id.c_str(), s.c_str(), u.c_str(), bytes.data(), bytes.size()); });
    }
    catch (winrt::hresult_error const& e) { log("Read error: " + winrt::to_string(e.message()), true); }
}

winrt::fire_and_forget WinBleCentral::setNotify(DevicePtr d, gatt::GattCharacteristic c, bool on)
{
    using Config = gatt::GattClientCharacteristicConfigurationDescriptorValue;
    auto self = shared_from_this();
    auto generation = d->generation;
    try {
        auto k = key(c.Service().Uuid(), c.Uuid());
        auto props = c.CharacteristicProperties();
        Config config = Config::None;
        if (on)
        {
            if (has(props, Props::Notify)) config = Config::Notify;
            else if (has(props, Props::Indicate)) config = Config::Indicate;
            else { log("Cannot subscribe to " + k, true); co_return; }
        }

        // Attach before enabling, so the first value isn't missed
        if (on && !d->subscriptions.count(k))
        {
            d->subscriptions[k] = c.ValueChanged(
                [weak = weak_from_this(), id = d->id, k](auto const&, auto const& args)
            {
                auto bytes = toBytes(args.CharacteristicValue());
                if (auto s = weak.lock())
                    s->run([p = s.get(), id, k, bytes]() mutable
                    {
                        auto [service, chr] = split(k);
                        p->emit([&](auto* o) { onNotificationRead(o, id.c_str(), service.c_str(), chr.c_str(), bytes.data(), bytes.size()); });
                    });
            });
        }

        auto status = co_await c.WriteClientCharacteristicConfigurationDescriptorAsync(config);
        if (!co_await onQueue() || closed || d->generation != generation) co_return;

        bool ok = status == GattCommunicationStatus::Success;
        if (ok) log((on ? "Subscribed to " : "Unsubscribed from ") + k);
        else log("Subscription change failed for " + k, true);

        if (on != ok)   // unsubscribed, or subscribing failed: detach
        {
            auto it = d->subscriptions.find(k);
            if (it != d->subscriptions.end()) { c.ValueChanged(it->second); d->subscriptions.erase(it); }
        }
    }
    catch (winrt::hresult_error const& e) { log("Subscribe error: " + winrt::to_string(e.message()), true); }
}

winrt::fire_and_forget WinBleCentral::writeValue(DevicePtr d, gatt::GattCharacteristic c,
                                                 std::vector<uint8_t> data)
{
    auto self = shared_from_this();
    try {
        auto u = toString(c.Uuid());
        auto props = c.CharacteristicProperties();
        gatt::GattWriteOption option;
        if (has(props, Props::WriteWithoutResponse)) option = gatt::GattWriteOption::WriteWithoutResponse;
        else if (has(props, Props::Write)) option = gatt::GattWriteOption::WriteWithResponse;
        else { log("Unable to write to " + u, true); co_return; }

        winrt::Windows::Storage::Streams::DataWriter writer;
        writer.WriteBytes(data);
        auto status = co_await c.WriteValueAsync(writer.DetachBuffer(), option);
        if (!co_await onQueue() || closed) co_return;

        if (status == GattCommunicationStatus::Success) log("Success writing to " + u);
        else log("Couldn't write to " + u, true);
    }
    catch (winrt::hresult_error const& e) { log("Write error: " + winrt::to_string(e.message()), true); }
}
