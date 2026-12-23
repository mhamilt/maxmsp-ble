#include "pch.h"
#include "WinBleCentral.hpp"
#include "../common/MaxBleCentral.h"

#include <cstring>

struct MaxBleCentral { std::shared_ptr<WinBleCentral> impl; };

namespace {
std::string str(const char* s) { return s ? s : ""; }

// ASSUMED write format: <device index | id> <service> <characteristic> <byte> [byte...]
std::string atomText(t_atom const* a)
{
    if (atom_gettype(a) == A_SYM) return atom_getsym(a)->s_name;
    return std::to_string((long long) atom_getlong(a));
}
}

extern "C" {

void bleCentralCTest(void) { post("BLE bridge OK"); }

MaxBleCentral* newBleCentralC(void)
{
    try {
        auto impl = std::make_shared<WinBleCentral>();
        impl->initialize();
        return new MaxBleCentral{ impl };
    }
    catch (winrt::hresult_error const&) {
        post("Could not start Bluetooth");
        return nullptr;
    }
}

void bleCentralCRelease(MaxBleCentral* t)
{
    if (!t) return;
    t->impl->shutdown();
    delete t;
}

#define BLE(name, params, call) void name params { if (t) t->impl->call; }

BLE(bleCentralCSetMaxObjRef, (MaxBleCentral* t, MaxExternalObject* o), setMaxObjectRef(o))
BLE(bleCentralCScan,        (MaxBleCentral* t), scan(false))
BLE(bleCentralCSniffScan,   (MaxBleCentral* t), scan(true))
BLE(bleCentralCStopScan,    (MaxBleCentral* t), stop())
BLE(bleCentralCGetDeviceList,   (MaxBleCentral* t), listDevices())
BLE(bleCentralCClearDiscovered, (MaxBleCentral* t), clear())
BLE(bleCentralCGetRssi, (MaxBleCentral* t, int i), getRssi(i))
BLE(bleCentralCSetRSSISensitity,    (MaxBleCentral* t, int v), setRssiSensitivity(v))
BLE(bleCentralCSetRSSIScanThreshold,(MaxBleCentral* t, int v), setRssiSensitivity(v))
BLE(bleCentralCSetReporting,    (MaxBleCentral* t, bool v), setReporting(v))
BLE(bleCentralCSetIgnoreiPhone, (MaxBleCentral* t, bool v), setIgnoreiPhone(v))
BLE(bleCentralCShouldKeepDeviceAtIndexAlive, (MaxBleCentral* t, int i, bool k), setKeepAlive(i, k))

BLE(bleCentralCConnectToFoundDevice, (MaxBleCentral* t, int i), connect(t->impl->idAtIndex(i)))
BLE(bleCentralCConnectToDeviceWithUUID, (MaxBleCentral* t, const char* u), connect(str(u)))
BLE(bleCentralCConnectToDeviceWithName, (MaxBleCentral* t, const char* n), connectByName(str(n)))
BLE(bleCentralCDisconnectFromFoundDevice, (MaxBleCentral* t, int i), disconnect(t->impl->idAtIndex(i)))
BLE(bleCentralCDisconnectFromDeviceWithUUID, (MaxBleCentral* t, const char* u), disconnect(str(u)))

BLE(bleCentralCReadCharacteristicWithDeviceUUID,
    (MaxBleCentral* t, const char* d, const char* s, const char* c), read(str(d), str(s), str(c)))
BLE(bleCentralCReadCharacteristicWithDeviceAtIndex,
    (MaxBleCentral* t, int i, const char* s, const char* c), read(t->impl->idAtIndex(i), str(s), str(c)))
BLE(bleCentralCReadAllCharacteristicWithDeviceUUID, (MaxBleCentral* t, const char* d), readAll(str(d)))
BLE(bleCentralCReadAllCharacteristicWithDeviceAtIndex, (MaxBleCentral* t, int i), readAll(t->impl->idAtIndex(i)))

BLE(bleCentralCSubscribeToCharacteristic,
    (MaxBleCentral* t, int i, const char* s, const char* c), subscribe(t->impl->idAtIndex(i), str(s), str(c), true))
BLE(bleCentralCSubscribeToCharacteristicWithDeviceUUID,
    (MaxBleCentral* t, const char* d, const char* s, const char* c), subscribe(str(d), str(s), str(c), true))
BLE(bleCentralCUnsubscribeToCharacteristic,
    (MaxBleCentral* t, int i, const char* s, const char* c), subscribe(t->impl->idAtIndex(i), str(s), str(c), false))
BLE(bleCentralCUnsubscribeToCharacteristicWithDeviceUUID,
    (MaxBleCentral* t, const char* d, const char* s, const char* c), subscribe(str(d), str(s), str(c), false))

#undef BLE

void bleCentralCScanForServices(MaxBleCentral* t, t_atom* argv, long argc)
{
    if (!t) return;
    std::vector<std::string> uuids;
    for (long i = 0; i < argc; ++i) uuids.push_back(atomText(argv + i));
    t->impl->scanForServices(uuids);
}

bool bleCentralCWriteToCharactaristic(MaxBleCentral* t, t_atom* argv, long argc)
{
    if (!t || argc < 4) return false;

    std::string device = atom_gettype(argv) == A_LONG
        ? t->impl->idAtIndex((int) atom_getlong(argv))
        : atomText(argv);

    std::vector<uint8_t> data;
    for (long i = 3; i < argc; ++i)
    {
        if (atom_gettype(argv + i) != A_LONG) return false;
        auto v = atom_getlong(argv + i);
        if (v < 0 || v > 255) return false;
        data.push_back((uint8_t) v);
    }

    t->impl->write(device, atomText(argv + 1), atomText(argv + 2), data);
    return !device.empty();
}

bool bleCentralCGetDeviceUUID(MaxBleCentral* t, int i, char* buffer, size_t size)
{
    if (!t || !buffer) return false;
    auto id = t->impl->idAtIndex(i);
    if (id.empty() || id.size() + 1 > size) return false;
    std::memcpy(buffer, id.c_str(), id.size() + 1);
    return true;
}

int bleCentralCGetNumberOfDevices(MaxBleCentral* t) { return t ? t->impl->numberOfDevices() : 0; }

void bleCentralCBlacklistStalledDevices(MaxBleCentral*) {}   // empty on macOS too

} // extern "C"
