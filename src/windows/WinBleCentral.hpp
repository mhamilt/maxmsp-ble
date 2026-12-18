/*

*/

#pragma once
// Windows BLE Interface
#include "pch.h"
#include <iostream>

#include <sstream>
#include <iomanip>
#include <string>
#include <functional>
#include <mutex>
#include <vector>
#include <optional>
#include "ext.h"
#include "..\common\MaxObject.h"

using namespace winrt::Windows::Foundation;
using namespace winrt::Windows::Foundation::Collections;
using namespace winrt::Windows::Devices::Bluetooth::Advertisement;
using namespace winrt::Windows::Devices::Bluetooth::GenericAttributeProfile;
using namespace winrt::Windows::Devices::Bluetooth;
using namespace winrt::Windows::Storage::Streams;

/// @brief Bluetooth Low Energy Central Delegate Class
///        The structure of the WinBleClass mimic that of the central manager delegate of the CoreBluetooth API
class WinBleCentral : public std::enable_shared_from_this<WinBleCentral>
{

public:
	WinBleCentral();
	~WinBleCentral();

	void initialize();
	void shutdown();
	/// @brief
	void scan();
	/// @brief
	/// @param serviceUUID
	/// @param argc
	void scanForService(t_atom* serviceUUID, long argc);
	/// @brief
	void stop();
	///
	void setSniffing(bool sniff);
	/// @brief
	/// @param deviceIndex
	void connectToFoundDevice(int deviceIndex);
	/// @brief
	/// @param uuid
	void connectToDeviceWithUUID(const char* uuid);
	/// @brief
	/// @param name
	void connectToDeviceWithName(const char* name);
	/// @brief
	/// @param deviceIndex
	void disconnectFromFoundDevice(int deviceIndex);
	/// @brief
	/// @param uuid
	void disconnectFromDeviceWithUUID(const char* uuid);
	/// @brief
	void clearDiscoveredPeripherals();
	/// @brief
	/// @param deviceIndex
	void getRssiOfFoundDevice(int deviceIndex);
	/// @brief
	void getFoundDeviceList();
	/// @brief
	/// @param rssiSensitivity
	void setRssiSensitivity(int rssiSensitivity);
	/// <summary>
	/// 
	/// </summary>
	/// <param name="charGUID"></param>
	/// <param name="serviceGUID"></param>
	/// <param name="function"></param>
	/// <param name=""></param>
	void forCharacteristicOfServiceOfDevicePerformCallback(winrt::guid charGUID, winrt::guid serviceGUID, BluetoothLEDevice& device, std::function<void(IAsyncOperation<GattCharacteristicsResult>, AsyncStatus)>);

	/// @brief
	/// @param shouldIgnore
	void setIgnoreiPhone(bool shouldIgnore);
	//void setMaxObjectRef(MaxExternalObject* extMaxObjectRef);
	void setReporting(bool reportingMode);
	void subscribeToCharacteristic(const char* cuuid,
		const char* suuid,
		int deviceIndex);
	/// 
	/// 
	/// @brief
	/// 
	void setDeviceShouldKeepAlive(int index, bool shouldKeepAlive);
	/// @brief
	/// @param extObjRef
	void setMaxObjectRef(MaxExternalObject* extObjRef);

	void getValueOfCharacteristicOfServiceOfDeviceAtIndex(const char* cuuid, const char* duuid, int deviceIndex);
	void subscribeToCharacteristicOfServiceOfDeviceAtIndex(const char* cuuid, const char* suuid, int deviceIndex);

private:

	BluetoothLEDevice* getDeviceAtIndex(int i);

	/// @brief
	/// @param
	/// @return
	std::string winrtGuidToString(winrt::guid);

	std::string bluetoothAddressToString(uint64_t);
	/// @brief
	/// @param windowsDeviceAddress
	void connectPeripheral(uint64_t windowsDeviceAddress);
	/// @brief
	/// @param device
	void discoverServices(BluetoothLEDevice device);
	/// @brief
	/// @param service
	void discoverCharacteristicsForService(GattDeviceService service);
	/// @brief
	/// @param characteristic
	void readValueForCharacteristic(GattCharacteristic& characteristic);
	/// @brief
	/// @param watcher
	/// @param eventArgs
	void didDiscoverPeripheral(BluetoothLEAdvertisementWatcher watcher, BluetoothLEAdvertisementReceivedEventArgs eventArgs);
	/// @brief
	void didCancelScanning();
	/// @brief
	void didDisconnectPeripheral();
	/// @brief
	void didFailToConnectPeripheral();
	/// @brief
	void didFailToDiscoverCharacteristicsForService();
	/// @brief
	void didFailToDiscoverServices();
	/// @brief
	void didFailToReadValueForCharacteristic();
	/// @brief
	void didDiscoverIncludedServicesForService();
	/// @brief
	/// @param services
	/// @param error
	void didDiscoverServices(IVectorView<GattDeviceService> services, GattCommunicationStatus error);
	/// @brief
	/// @param characteristics
	/// @param error
	void didDiscoverCharacteristicsForService(IVectorView<GattCharacteristic> characteristics, GattCommunicationStatus error);
	/// @brief
	/// @param value
	/// @param error
	void didReadValueForCharacteristic(GattCharacteristic characteristic, winrt::Windows::Storage::Streams::IBuffer value, GattCommunicationStatus error);
	/// @brief
	void didUpdateValueForDescriptor();
	/// @brief
	void didUpdateValueForCharacteristic();
	/// @brief
	void didDiscoverDescriptorsForCharacteristic();
	/// @brief
	void postCharacteristicDescription();
	/// @brief
	/// @param device
	void printDeviceDescription(BluetoothLEAdvertisementReceivedEventArgs device);
	/// @brief
	/// @param
	/// @return
	bool isPeripheralNew(BluetoothLEAdvertisementReceivedEventArgs);

	/// @brief keeps the GattCommunication status feedback a little tidier. Simply appends the status to the give string.
	/// @param  reference to stream to be printed
	/// @param  GattCommunicationStatus from Async operation
	void appendGattCommunicationStatus(std::stringstream&, GattCommunicationStatus);
	///
	bool isReporting();
	BluetoothLEDevice* getFoundDeviceWithUUID(uint64_t windowsDeviceAddress);
private:
	struct DiscoveredPeripheral
	{
		BluetoothLEDevice device;
		int16_t rssi;
	};
	/// @brief
	std::vector<uint64_t> discoveredPeripheralUUIDs;
	///
	// std::vector<BluetoothLEAdvertisementReceivedEventArgs> discoveredPeripherals;
	std::vector<DiscoveredPeripheral> discoveredPeripherals;
	///
	bool shouldReport = true;
	///
	uint32_t connectDeviceIndex = 0;
	///
	int rssiSensitivity = 127;
	///
	BluetoothLEAdvertisementWatcher bleWatcher;
	/// @brief
	bool connecting = false;
	/// @brief pointer to max object that own the WinBleCentral object
	MaxExternalObject* maxObjectRef;
	///
	bool shuttingDown = false;
	///
	bool isSniffing = false;
	///
	std::mutex lifecycleMutex;
	///
	std::weak_ptr<WinBleCentral> weakSelf;
};
