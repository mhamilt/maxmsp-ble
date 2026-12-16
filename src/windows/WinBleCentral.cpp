#include "WinBleCentral.hpp"
#include "..\common\MaxObject.h"
#include "pch.h"

//--------------------------------------------------------------------------------------------

std::string bytesToHexString(const uint8_t *v, const size_t s) {
  std::stringstream ss;

  ss << std::uppercase << std::hex << std::setfill('0');

  for (int i = 0; i < s; i++)
    ss << std::uppercase << std::hex << std::setw(2) << static_cast<int>(v[i]);

  return ss.str();
}

winrt::guid charUUIDToGUID(const char *uuid) {
  std::string uuidString = uuid;
  if (uuidString.length() == 4) {
    return GattCharacteristic::ConvertShortIdToUuid(
        (uint16_t)std::stoul(uuidString, nullptr, 16));
  }

  std::wstring wuuid = std::wstring(uuidString.begin(), uuidString.end());
  return winrt::guid(wuuid);
}

//--------------------------------------------------------------------------------------------
WinBleCentral::WinBleCentral()
    : shouldReport(true), connectDeviceIndex(0), rssiSensitivity(127),
      connecting(false), maxObjectRef(nullptr), shuttingDown(false) {}
//--------------------------------------------------------------------------------------------
WinBleCentral::~WinBleCentral() { shutdown(); }

void WinBleCentral::initialize() {
  std::lock_guard<std::mutex> lock(lifecycleMutex);

  if (shuttingDown)
    return;

  weakSelf = weak_from_this();

  shuttingDown = false;
  connecting = false;
  connectDeviceIndex = 0;

  discoveredPeripheralUUIDs.clear();
  discoveredPeripherals.clear();

  bleWatcher = BluetoothLEAdvertisementWatcher();
  bleWatcher.ScanningMode(BluetoothLEScanningMode::Active);

  bleWatcher.Received(
      winrt::auto_revoke,
      [weakSelf = this->weakSelf](
          BluetoothLEAdvertisementWatcher const &watcher,
          BluetoothLEAdvertisementReceivedEventArgs const &args) {
        if (auto self = weakSelf.lock()) {
          if (!self->shuttingDown) {
            self->didDiscoverPeripheral(watcher, args);
          }
        }
      });

  // bleWatcher.Received([weakSelf =
  // this->weakSelf](BluetoothLEAdvertisementWatcher watcher,
  // BluetoothLEAdvertisementReceivedEventArgs eventArgs)
  // {
  //     auto self = weakSelf.lock();
  // if (!self)
  //     return;
  //     self->didDiscoverPeripheral(watcher, eventArgs);
  // });

  bleWatcher.Stopped(
      [weakSelf = this->weakSelf](
          BluetoothLEAdvertisementWatcher watcher,
          BluetoothLEAdvertisementWatcherStoppedEventArgs eventArgs) {
        auto self = weakSelf.lock();
        if (!self)
          return;
        self->didCancelScanning();
      });
}

void WinBleCentral::shutdown() {
  {
    std::lock_guard<std::mutex> lock(lifecycleMutex);

    if (shuttingDown)
      return;

    shuttingDown = true;
  }

  // Stop BLE scanning
  try {
    if (bleWatcher) {
      if (bleWatcher.Status() ==
          BluetoothLEAdvertisementWatcherStatus::Started) {
        bleWatcher.Stop();
      }

      bleWatcher.Received(nullptr);
    }
  } catch (const winrt::hresult_error &e) {
    std::cerr << "BLE shutdown error: " << winrt::to_string(e.message())
              << std::endl;
  }

  // Reset internal state
  {
    std::lock_guard<std::mutex> lock(lifecycleMutex);

    connecting = false;
    discoveredPeripheralUUIDs.clear();
    discoveredPeripherals.clear();

    maxObjectRef = nullptr;
  }
}
//--------------------------------------------------------------------------------------------
void WinBleCentral::scan() {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Start Scanning\n");
  bleWatcher.Start();
}

void WinBleCentral::setSniffing(bool sniff) {
  isSniffing = sniff;  
}

void WinBleCentral::scanForService(t_atom *serviceUUID, long argc) {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Not yet implemented on Windows");
}
//--------------------------------------------------------------------------------------------
void WinBleCentral::stop() {
  isSniffing = false;
  bleWatcher.Stop();
}
//--------------------------------------------------------------------------------------------
void WinBleCentral::connectToFoundDevice(int deviceIndex) {
  uint64_t deviceAddress =
      discoveredPeripherals[deviceIndex].BluetoothAddress();
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Connect to: %s",
                bluetoothAddressToString(deviceAddress).c_str());
  connectPeripheral(deviceAddress);
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::connectToDeviceWithUUID(const char *uuid) {
  std::string uuidString = std::string(uuid);

  for (auto &device : discoveredPeripherals) {
    if (uuidString.compare(
            bluetoothAddressToString(device.BluetoothAddress()))) {
      connectPeripheral(device.BluetoothAddress());
      break;
    }
  }
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::connectToDeviceWithName(const char *name) {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Not yet implemented on Windows");
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::disconnectFromFoundDevice(int deviceIndex) {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Not yet implemented on Windows");
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::disconnectFromDeviceWithUUID(const char *uuid) {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Not yet implemented on Windows");
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::clearDicoveredPeripherals() {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Device List Cleared");
  discoveredPeripherals.clear();
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::getRssiOfFoundDevice(int deviceIndex) {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Not yet implemented on Windows");
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::getFoundDeviceList() {
  for (size_t i = 0; i < discoveredPeripherals.size(); i++) {
    if (shouldReport)
      object_post(
          (t_object *)maxObjectRef, "%d, UUID: %s, RSSI: %d\n", i,
          bluetoothAddressToString(discoveredPeripherals[i].BluetoothAddress())
              .c_str(),
          (int)discoveredPeripherals[i].RawSignalStrengthInDBm());

    outputFoundDevice(
        maxObjectRef, i,
        bluetoothAddressToString(discoveredPeripherals[i].BluetoothAddress())
            .c_str(),
        discoveredPeripherals[i].RawSignalStrengthInDBm());
  }
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::setRssiSensitivity(int rssiSensitivity) {
  this->rssiSensitivity = rssiSensitivity;
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::setIgnoreiPhone(bool shouldIgnore) {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Not yet implemented on Windows");
}
//--------------------------------------------------------------------------------------------

void WinBleCentral::setReporting(bool reportingMode) {
  this->shouldReport = reportingMode;
}
//--------------------------------------------------------------------------------------------

void WinBleCentral::subscribeToCharacteristic(const char *cuuid,
                                              const char *suuid,
                                              int deviceIndex) {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Not yet implemented on Windows");
}

//--------------------------------------------------------------------------------------------

void WinBleCentral::setDeviceShouldKeepAlive(int i, bool keepAlive) {}

//--------------------------------------------------------------------------------------------

void WinBleCentral::setMaxObjectRef(MaxExternalObject *extObjRef) {
  maxObjectRef = extObjRef;
}

void WinBleCentral::getValueOfCharacteristicOfServiceOfDeviceAtIndex(
    const char *cuuid, const char *suuid, int deviceIndex) {
  winrt::guid charGuid = charUUIDToGUID(cuuid);
  winrt::guid serviceGuid = charUUIDToGUID(suuid);
  auto device = getDeviceAtIndex(deviceIndex);

  if (!device)
    return;

  device.GetGattServicesForUuidAsync(serviceGuid)
      .Completed([weakSelf = this->weakSelf, charGuid](auto const &sender,
                                                       auto status) {
        if (status != AsyncStatus::Completed)
          return;
        auto self = weakSelf.lock();
        if (!self)
          return;

        auto result = sender.get();
        if (!result || result.Status() != GattCommunicationStatus::Success) {
          self->didFailToDiscoverServices();
          return;
        }

        self->didDiscoverServices(result.Services(), result.Status())
      });
}

void WinBleCentral::subscribeToCharacteristicOfServiceOfDeviceAtIndex(
    const char *cuuid, const char *suuid, int deviceIndex) {
  post("subscribe to %s", cuuid);
  winrt::guid charGuid = charUUIDToGUID(cuuid);
  winrt::guid serviceGuid = charUUIDToGUID(suuid);

  auto deviceAdvert = getDeviceAtIndex(deviceIndex);
  if (!deviceAdvert)
    return;

  BluetoothLEDevice::FromBluetoothAddressAsync(deviceAdvert->BluetoothAddress())
      .Completed([weakSelf = this->weakSelf, charGuid,
                  serviceGuid](IAsyncOperation<BluetoothLEDevice> sender,
                               AsyncStatus status) {
        auto self = weakSelf.lock();
        if (!self)
          return;

        if (status != winrt::Windows::Foundation::AsyncStatus::Completed) {
          self->didFailToConnectPeripheral();
          return;
        }

        auto device = sender.GetResults();

        if (!device) {
          self->didFailToConnectPeripheral();
          return;
        }

        post("device connected");

        self->forCharacteristicOfServiceOfDevicePerformCallback(
            charGuid, serviceGuid, device,
            [weakSelf](IAsyncOperation<GattCharacteristicsResult> sender,
                       AsyncStatus status) {
              auto self = weakSelf.lock();
              if (!self)
                return;

              auto result = sender.GetResults();

              if (!result)
                return;

              post("got characteristics");

              for (auto &character : result.Characteristics()) {
                post("%s", self->winrtGuidToString(character.Uuid()).c_str());
                auto token = character.ValueChanged(
                    [weakSelf](GattCharacteristic characteristic,
                               GattValueChangedEventArgs args) {
                      auto self = weakSelf.lock();
                      if (!self)
                        return;

                      post("subscribe");
                    });

                character
                    .WriteClientCharacteristicConfigurationDescriptorAsync(
                        GattClientCharacteristicConfigurationDescriptorValue::
                            Notify)
                    .Completed(
                        [](IAsyncOperation<GattCommunicationStatus> sender,
                           AsyncStatus status) {
                          post("write config sync status %d: %d", (int)status,
                               (int)sender.GetResults());
                        });
              }
            });
      });
}

//--------------------------------------------------------------------------------------------

BluetoothLEDevice *WinBleCentral::getDeviceAtIndex(int i) {
  if (i < discoveredPeripherals.size())
    return &discoveredPeripherals[i];

  post("Device Index %d is out of range", i);
  return nullptr;
}

std::string WinBleCentral::winrtGuidToString(winrt::guid uuid) {
  char uuidCStr[34];
  uint64_t d6 = *((uint64_t *)&uuid.Data4[2]);
  if (uuid.Data2 == 0)
    sprintf(uuidCStr, "%04X", uuid.Data1);
  else
    sprintf(uuidCStr, "%08X-%04X-%04X-%02X%02X-%06X", uuid.Data1, uuid.Data2,
            uuid.Data3, uuid.Data4[0], uuid.Data4[1], d6);
  std::string guid = std::string(uuidCStr);
  return guid;
}

std::string WinBleCentral::bluetoothAddressToString(uint64_t address) {
  char addressStr[13];
  sprintf(addressStr, "%012llX", address);
  return std::string(addressStr);
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::connectPeripheral(uint64_t windowsDeviceAddress) {
  BluetoothLEDevice::FromBluetoothAddressAsync(windowsDeviceAddress)
      .Completed(
          [weakSelf = this->weakSelf](IAsyncOperation<BluetoothLEDevice> sender,
                                      AsyncStatus status) {
            auto self = weakSelf.lock();
            if (!self)
              return;

            auto device = sender.GetResults();

            if (!device) {
              self->didFailToConnectPeripheral();
              return;
            }

            switch (status) {
            case winrt::Windows::Foundation::AsyncStatus::Completed:
              self->didConnectPeripheral(device);
              break;
            case winrt::Windows::Foundation::AsyncStatus::Canceled:
            case winrt::Windows::Foundation::AsyncStatus::Error:
            case winrt::Windows::Foundation::AsyncStatus::Started:
              self->didFailToConnectPeripheral();
            }
          });
}

void WinBleCentral::discoverServices(BluetoothLEDevice device) {
  device.GetGattServicesAsync().Completed(
      [weakSelf =
           this->weakSelf](IAsyncOperation<GattDeviceServicesResult> sender,
                           AsyncStatus status) {
        auto self = weakSelf.lock();
        if (!self)
          return;
        GattDeviceServicesResult result = sender.get();
        if (!result) {
          self->didFailToDiscoverServices();
          return;
        }
        switch (status) {
        case winrt::Windows::Foundation::AsyncStatus::Completed:
          self->didDiscoverServices(result.Services(), result.Status());
          break;
        case winrt::Windows::Foundation::AsyncStatus::Canceled:
        case winrt::Windows::Foundation::AsyncStatus::Error:
        case winrt::Windows::Foundation::AsyncStatus::Started:
          self->didFailToDiscoverServices();
        }
      });
}

void WinBleCentral::discoverCharacteristicsForService(
    GattDeviceService service) {
  service.GetCharacteristicsAsync().Completed(
      [weakSelf =
           this->weakSelf](IAsyncOperation<GattCharacteristicsResult> sender,
                           AsyncStatus status) {
        auto self = weakSelf.lock();
        if (!self)
          return;
        GattCharacteristicsResult result = sender.get();
        if (!result) {
          self->didFailToDiscoverCharacteristicsForService();
          return;
        }
        switch (status) {
        case winrt::Windows::Foundation::AsyncStatus::Completed:
          self->didDiscoverCharacteristicsForService(result.Characteristics(),
                                                     result.Status());
          break;
        case winrt::Windows::Foundation::AsyncStatus::Canceled:
        case winrt::Windows::Foundation::AsyncStatus::Error:
        case winrt::Windows::Foundation::AsyncStatus::Started:
          self->didFailToDiscoverCharacteristicsForService();
        }
      });
}

void WinBleCentral::readValueForCharacteristic(
    GattCharacteristic &characteristic) {
  characteristic.ReadValueAsync().Completed(
      [weakSelf = this->weakSelf, characteristic](
          IAsyncOperation<GattReadResult> sender, AsyncStatus status) {
        auto self = weakSelf.lock();
        if (!self)
          return;
        GattReadResult result = sender.get();
        if (!result) {
          self->didFailToReadValueForCharacteristic();
          return;
        }
        switch (status) {
        case winrt::Windows::Foundation::AsyncStatus::Completed:
          self->didReadValueForCharacteristic(characteristic, result.Value(),
                                              result.Status());
          break;
        case winrt::Windows::Foundation::AsyncStatus::Canceled:
        case winrt::Windows::Foundation::AsyncStatus::Error:
        case winrt::Windows::Foundation::AsyncStatus::Started:
          self->didFailToReadValueForCharacteristic();
        }
      });
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::didDiscoverPeripheral(
    BluetoothLEAdvertisementWatcher watcher,
    BluetoothLEAdvertisementReceivedEventArgs eventArgs) {
  if (!isPeripheralNew(eventArgs) ||
      abs(eventArgs.RawSignalStrengthInDBm()) > rssiSensitivity)
    return;

  BluetoothLEDevice::FromBluetoothAddressAsync(eventArgs.BluetoothAddress())
      .Completed([weakSelf = this->weakSelf, eventArgs](auto const &operation,
                                                        auto const &status) {
        if (status != winrt::Windows::Foundation::AsyncStatus::Completed)
          return;

        auto self = weakSelf.lock();

        if (!self || self->shuttingDown)
          return;

        auto device = operation.GetResults();

        if (!device)
          return;

        self->discoveredPeripheralUUIDs.push_back(device.BluetoothAddress());

        self->discoveredPeripherals.push_back(device);

        if (self->shouldReport)
          self->printDeviceDescription(eventArgs);

        outputFoundDevice(
            self->maxObjectRef, self->discoveredPeripherals.size() - 1,
            bluetoothAddressToString(device.BluetoothAddress()).c_str(),
            eventArgs.RawSignalStrengthInDBm());
      });
}

void WinBleCentral::didCancelScanning() {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Stopped Scanning");
}

//--------------------------------------------------------------------------------------------
// void WinBleCentral::didConnectPeripheral(BluetoothLEDevice &device) {
//   device.ConnectionStatusChanged(
//       [weakSelf = this->weakSelf](BluetoothLEDevice device,
//                                   IInspectable const &sender) {
//         auto self = weakSelf.lock();
//         if (!self)
//           return;

//         switch (device.ConnectionStatus()) {
//         case BluetoothConnectionStatus::Connected:
//           break;
//         case BluetoothConnectionStatus::Disconnected:
//           // attempt reconnect if keep alive
//           break;
//         }
//       });

//   if (shouldReport)
//     object_post((t_object *)maxObjectRef, "Connected to: %s <%ls>",
//                 bluetoothAddressToString(device.BluetoothAddress()).c_str(),
//                 device.Name().c_str());
//   discoverServices(device);
// }

//--------------------------------------------------------------------------------------------
void WinBleCentral::didDiscoverIncludedServicesForService() {}

//--------------------------------------------------------------------------------------------
void WinBleCentral::didDiscoverServices(IVectorView<GattDeviceService> services,
                                        GattCommunicationStatus status) {
  if (status != GattCommunicationStatus::Success)
    return;

  for (auto service : result.Services()) {

    service.GetCharacteristicsForUuidAsync(charGuid).Completed(
        [weakSelf = this->weakSelf](auto const &sender, auto status) {
          auto self = weakSelf.lock();

          if (!self || self->shuttingDown)
            return;

          if (status != AsyncStatus::Completed)
            return;

          auto result = sender.get();

          if (!result || result.Status() != GattCommunicationStatus::Success)
            return;

          self->didDiscoverCharacteristics(result.Characteristics(),
                                           result.Status());
        });
  }
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::didDiscoverCharacteristicsForService(
    IVectorView<GattCharacteristic> characteristics,
    GattCommunicationStatus status) {
  if (status != GattCommunicationStatus::Success) {
    std::stringstream ss;
    ss << "Device: "
       << bluetoothAddressToString(
              characteristics.GetAt(0).Service().Device().BluetoothAddress())
       << " Service: "
       << winrtGuidToString(characteristics.GetAt(0).Service().Uuid())
       << " Characteristics: ";
    appendGattCommunicationStatus(ss, status);

    if (shouldReport)
      object_post((t_object *)maxObjectRef, "%s", ss.str().c_str());
    return;
  }

  for (auto characteristic : characteristics) {

    characteristic.ReadValueAsync().Completed(
        [self, characteristic](auto const &sender, auto status) {
          if (status != AsyncStatus::Completed)
            return;
          auto result = sender.get();
          if (!result || result.Status() != GattCommunicationStatus::Success)
            return;

          self->didReadValueForCharacteristic(characteristic, result.Value())
        });
  }
}

void WinBleCentral::didReadValueForCharacteristic(
    GattCharacteristic characteristic,
    winrt::Windows::Storage::Streams::IBuffer value,
    GattCommunicationStatus status) {

  std::string dataHex = bytesToHexString(value.data(), value.Length());

  if (shouldReport)
    object_post(
        (t_object *)maxObjectRef, "Device: %s Service: %s Char: %s Value: %s",
        bluetoothAddressToString(
            characteristic.Service().Device().BluetoothAddress())
            .c_str(),
        winrtGuidToString(characteristic.Service().Uuid()).c_str(),
        winrtGuidToString(characteristic.Uuid()).c_str(), dataHex.c_str());

  onCharacteristicRead(
      maxObjectRef, characteristic.Service().DeviceId().c_str(),
      winrtGuidToString(characteristic.Service().Uuid()).c_str(),
      winrtGuidToString(characteristic.Uuid()).c_str(), value.data(),
      value.Length());
}

//--------------------------------------------------------------------------------------------
void WinBleCentral::didUpdateValueForDescriptor() {}

//--------------------------------------------------------------------------------------------
void WinBleCentral::didUpdateValueForCharacteristic() {}

//--------------------------------------------------------------------------------------------
void WinBleCentral::didDiscoverDescriptorsForCharacteristic() {}

//--------------------------------------------------------------------------------------------
void WinBleCentral::postCharacteristicDescription() {}
//--------------------------------------------------------------------------------------------
void WinBleCentral::printDeviceDescription(
    BluetoothLEAdvertisementReceivedEventArgs device) {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Index: %d, Address: %s, RSSI: %d\n",
                discoveredPeripherals.size() - 1,
                bluetoothAddressToString(device.BluetoothAddress()).c_str(),
                device.RawSignalStrengthInDBm());
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "------------------------");
}
//--------------------------------------------------------------------------------------------
bool WinBleCentral::isPeripheralNew(
    BluetoothLEAdvertisementReceivedEventArgs eventArgs) {
  return (discoveredPeripheralUUIDs.empty() ||
          !(std::find(discoveredPeripheralUUIDs.begin(),
                      discoveredPeripheralUUIDs.end(),
                      eventArgs.BluetoothAddress()) !=
            discoveredPeripheralUUIDs.end()));
}

void WinBleCentral::forCharacteristicOfServiceOfDevicePerformCallback(
    winrt::guid charGUID, winrt::guid serviceGUID, BluetoothLEDevice &device,
    std::function<void(IAsyncOperation<GattCharacteristicsResult>, AsyncStatus)>
        callback) {
  device.GetGattServicesForUuidAsync(serviceGUID)
      .Completed([weakSelf = this->weakSelf, charGUID,
                  callback](IAsyncOperation<GattDeviceServicesResult> sender,
                            AsyncStatus status) {
        auto self = weakSelf.lock();
        if (!self)
          return;

        if (status != winrt::Windows::Foundation::AsyncStatus::Completed)
          return;

        GattDeviceServicesResult result = sender.get();
        if (!result) {
          self->didFailToDiscoverServices();
          return;
        }

        post("got services");

        for (auto &service : result.Services()) {
          service.GetCharacteristicsForUuidAsync(charGUID).Completed(callback);
        }
      });
}
//--------------------------------------------------------------------------------------------
void WinBleCentral::didDisconnectPeripheral() {}

//--------------------------------------------------------------------------------------------
void WinBleCentral::didFailToConnectPeripheral() {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Failed to Connect");
}
void WinBleCentral::didFailToDiscoverServices() {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Failed to Discover Services");
}

void WinBleCentral::didFailToDiscoverCharacteristicsForService() {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Failed to Discover Characteristics");
}

void WinBleCentral::didFailToReadValueForCharacteristic() {
  if (shouldReport)
    object_post((t_object *)maxObjectRef, "Failed to Read Value");
}

void WinBleCentral::appendGattCommunicationStatus(
    std::stringstream &ss, GattCommunicationStatus status) {
  switch (status) {
  case winrt::Windows::Devices::Bluetooth::GenericAttributeProfile::
      GattCommunicationStatus::Unreachable:
    ss << "Unreachable";
    break;
  case winrt::Windows::Devices::Bluetooth::GenericAttributeProfile::
      GattCommunicationStatus::ProtocolError:
    ss << "ProtocolError";
    break;
  case winrt::Windows::Devices::Bluetooth::GenericAttributeProfile::
      GattCommunicationStatus::AccessDenied:
    ss << "AccessDenied";
    break;
  }
}

bool WinBleCentral::isReporting() { return this->shouldReport; }