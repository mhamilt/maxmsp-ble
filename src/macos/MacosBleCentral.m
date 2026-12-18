//------------------------------------------------------------------------------
#import "MacosBleCentral.h"
//------------------------------------------------------------------------------
@implementation MacosBleCentral
//------------------------------------------------------------------------------
- (instancetype)init
{
    dispatch_queue_t newQueue = dispatch_queue_create("com.cycling74.max-ble-queue",
                                                      DISPATCH_QUEUE_SERIAL);
    return [self initWithQueue:newQueue];
}
////------------------------------------------------------------------------------
- (instancetype)initWithQueue: (dispatch_queue_t) centralDelegateQueue
{
    self = [super init];
    if (self)
    {
        discoveredPeripherals = [[NSMutableArray alloc] init];
        discoveredPeripheralsRSSIs = [[NSMutableArray alloc] init];
        blacklistPeripherals = [[NSMutableArray alloc] init];
        servicesToScan = [[NSMutableArray alloc] init];
        bleQueue = centralDelegateQueue;
        manager = [[CBCentralManager alloc] initWithDelegate: self
                                                       queue: bleQueue];
        
        pendingCallbacks = [[NSMutableDictionary alloc] init];
        shouldReport = YES;
        shouldConnect = NO;
        ignoreUnconnectable = NO;
        rssiSensitivity = 127;
        ignoreiPhone = NO;
        noNameString = "<no name>";
        isSniffing = false;
    }
    return self;
}

//------------------------------------------------------------------------------

#pragma mark Manager Methods

- (void)centralManager:(CBCentralManager *)central
 didDiscoverPeripheral:(CBPeripheral *)aPeripheral
     advertisementData:(NSDictionary<NSString *,id> *)advertisementData
                  RSSI:(NSNumber *)RSSI
{
    
    if (isSniffing) {
        if(shouldReport)
        {
            NSString* deviceName = ((aPeripheral.name) ?
                                    [NSString stringWithFormat:@"<Name: %@>,",
                                     aPeripheral.name] :
                                    [NSString stringWithFormat:@""]);
            
            post("%s UUID: %s, RSSI: %d\n",
                 deviceName.UTF8String,
                 aPeripheral.identifier.UUIDString.UTF8String,
                 RSSI.intValue);
            
            if(advertisementData[CBAdvertisementDataServiceUUIDsKey])
            {
                NSArray* advertisedServices =  (advertisementData[CBAdvertisementDataServiceUUIDsKey]);
                post("Services: %s", advertisedServices.description.UTF8String);
            }
            
            post("------------------------");
        }
        
        atom_setsym (maxObjectRef->outputList + 0, gensym(aPeripheral.identifier.UUIDString.UTF8String));
        atom_setsym (maxObjectRef->outputList + 1, gensym((aPeripheral.name) ? aPeripheral.name.UTF8String : noNameString));
        atom_setlong(maxObjectRef->outputList + 2, (t_atom_long) RSSI.intValue);
        outlet_list(maxObjectRef->device_discovery_outlet4, 0L, 3, maxObjectRef->outputList);
    }
    else if (![discoveredPeripherals containsObject: aPeripheral]
             && ! [blacklistPeripherals containsObject: aPeripheral]
             && (abs(RSSI.intValue) < abs(rssiSensitivity) && RSSI.intValue < 0)
             && !(advertisementData[@"kCBAdvDataAppleMfgData"] && ignoreiPhone)
             )
    {
        NSUInteger deviceIndex = discoveredPeripherals.count;
        
        if(shouldReport)
        {
            NSString* deviceName = ((aPeripheral.name) ?
                                    [NSString stringWithFormat:@"<Name: %@>,",
                                     aPeripheral.name] :
                                    [NSString stringWithFormat:@""]);
            
            post("Index: %d, %s UUID: %s, RSSI: %d\n",
                 deviceIndex,
                 deviceName.UTF8String,
                 aPeripheral.identifier.UUIDString.UTF8String,
                 RSSI.intValue);
            
            if(advertisementData[CBAdvertisementDataServiceUUIDsKey])
            {
                NSArray* advertisedServices =  (advertisementData[CBAdvertisementDataServiceUUIDsKey]);
                post("Services: %s", advertisedServices.description.UTF8String);
            }
            
            post("------------------------");
        }
        
        [discoveredPeripherals addObject:aPeripheral];
        [discoveredPeripheralsRSSIs addObject:RSSI];
        
        outputFoundDeviceList(maxObjectRef,
                              deviceIndex,
                              aPeripheral.identifier.UUIDString.UTF8String,
                              (aPeripheral.name) ? aPeripheral.name.UTF8String : noNameString,
                              RSSI.intValue);
    }
}

//------------------------------------------------------------------------------
- (void) centralManager:(CBCentralManager *)central
   didConnectPeripheral:(CBPeripheral *)aPeripheral
{
    [aPeripheral setDelegate:self];
    
    if (shouldReport)
    {
        post("Connected to %s\n",
             ((aPeripheral.name) ?
              aPeripheral.name.UTF8String
              : aPeripheral.identifier.UUIDString.UTF8String));
    }
    
    onDeviceConnectionStateChange(maxObjectRef,
                                  [self getIndexOfDevice:aPeripheral],
                                  aPeripheral.identifier.UUIDString.UTF8String,
                                  (aPeripheral.name) ? aPeripheral.name.UTF8String : noNameString,
                                  true);
    
    NSMutableArray *callbacks = self->pendingCallbacks[aPeripheral.identifier];
    
    if (callbacks.count > 0) {
        for (void (^callback)(void) in callbacks) {
            callback();
        }
        [self->pendingCallbacks removeObjectForKey:aPeripheral.identifier];
        return;
    }
    
    [aPeripheral discoverServices:nil];
}
//------------------------------------------------------------------------------
- (void)centralManagerDidUpdateState:(CBCentralManager *)manager
{
    switch ([manager state]) {
            
        case CBManagerStateUnknown:
            post("CBManagerStateUnknown");
            break;
        case CBManagerStateResetting:
            post("CBManagerStateResetting");
            break;
        case CBManagerStateUnsupported:
            post("CBManagerStateUnsupported");
            break;
        case CBManagerStateUnauthorized:
            post("CBManagerStateUnauthorized");
            break;
        case CBManagerStatePoweredOff:
            post("CBManagerStatePoweredOff");
            break;
        case CBManagerStatePoweredOn:
            post("CBManagerStatePoweredOn");
            break;
    }
}
//------------------------------------------------------------------------------
// Invoked whenever an existing connection with the peripheral is torn down.
- (void) centralManager: (CBCentralManager *)central
didDisconnectPeripheral: (CBPeripheral *)aPeripheral
                  error: (NSError *)error
{
    onDeviceConnectionStateChange(maxObjectRef,
                                  [self getIndexOfDevice:aPeripheral],
                                  aPeripheral.identifier.UUIDString.UTF8String,
                                  (aPeripheral.name) ? aPeripheral.name.UTF8String : noNameString,
                                  false);
    
    NSMutableArray *callbacks = self->pendingCallbacks[aPeripheral.identifier];
    [self->pendingCallbacks removeObjectForKey:aPeripheral.identifier];
}
//------------------------------------------------------------------------------
// Invoked whenever the central manager fails to create a connection with the peripheral.
- (void) centralManager:(CBCentralManager *)central
didFailToConnectPeripheral:(CBPeripheral *)aPeripheral
                  error:(NSError *)error
{
    // send failed message out of outlet 3
    onDeviceConnectionStateChange(maxObjectRef,
                                  [self getIndexOfDevice:aPeripheral],
                                  aPeripheral.identifier.UUIDString.UTF8String,
                                  (aPeripheral.name) ? aPeripheral.name.UTF8String : noNameString,
                                  false);
    if(shouldReport)
    {
        post("Failed to connect to peripheral: %s Error: %s",
             ((aPeripheral.name) ?
              aPeripheral.name.UTF8String
              : aPeripheral.identifier.UUIDString.UTF8String),
             [[error localizedDescription] UTF8String]);
    }
    
    NSMutableArray *callbacks = self->pendingCallbacks[aPeripheral.identifier];
    [self->pendingCallbacks removeObjectForKey:aPeripheral.identifier];
    
}
//------------------------------------------------------------------------------
#pragma mark Interface Methods

- (void) scan;
{
    dispatch_async(bleQueue, ^{
        [self->servicesToScan removeAllObjects];
        [self startScan];
    });
}

- (void) startScan
{
    
    if (![manager isScanning])
    {
        post("Start scanning\n");
        post("------------------------");
    }
    
    [manager scanForPeripheralsWithServices: ((servicesToScan.count) ? servicesToScan : nil)
                                    options: @{CBCentralManagerScanOptionAllowDuplicatesKey: @YES}];
}

- (void)scanForService: (t_atom*) serviceUUIDs
                 count: (long) argc
{
    dispatch_async(bleQueue, ^{
        for (int i = 0; i < argc; i++)
        {
            CBUUID* serviceToScanFor =  [self getValidCBUUID:[[NSString alloc]
                                                              initWithUTF8String:atom_getsym(serviceUUIDs + i)->s_name]];
            
            if(serviceToScanFor)
                [self->servicesToScan addObject:serviceToScanFor];
        }
        
        if(self->servicesToScan)
        {
            [self startScan];
        }
        else
        {
            post("no valid service to scan for");
        }
    });
}

- (void) stop;
{
    dispatch_async(bleQueue, ^{
        post("Stop scanning\n");
        self->shouldConnect = NO;
        self->isSniffing = false;
        [self->manager stopScan];
    });
}

/// Sniff is a scan where no internal record of found devices is kept. Every device found will be sent out.
- (void) sniff;
{
    dispatch_async(bleQueue, ^{
        self->isSniffing = true;
        if (![self->manager isScanning])
        {
            post("Start scanning\n");
            post("------------------------");
        }
        
        [self->manager scanForPeripheralsWithServices: ((self->servicesToScan.count) ? self->servicesToScan : nil)
                                              options: @{CBCentralManagerScanOptionAllowDuplicatesKey: @YES}];
    });
}


- (void) connectToFoundDevice: (int) deviceIndex
{
    dispatch_async(bleQueue, ^{
        CBPeripheral* device = [self getDeviceAtIndex:deviceIndex];
        if (device)
            [self connectToDevice:device
                      withOptions:nil];
    });
}

- (void)connectToDeviceWithUUID: (const char*) duuid
{
    if (!duuid)
        return;
    
    NSString* uuidString =
    [[NSString alloc] initWithUTF8String:duuid];
    
    if (!uuidString)
        return;
    
    dispatch_async(bleQueue, ^{
        NSUUID* deviceUUID = [self getValidUUID: uuidString];
        if(deviceUUID)
        {
            CBPeripheral* device = [self getPeriphralWithUUID: deviceUUID];
            if (device)
                [self  connectToDevice:device
                           withOptions:nil];
            else
                post("Device %s not found", duuid);
        }
    });
}

- (void)connectToDeviceWithName: (const char*) name
{
    dispatch_async(bleQueue, ^{
        BOOL deviceFound = NO;
        NSString* deviceName = [[NSString alloc] initWithUTF8String:name];
        
        for (CBPeripheral* device in self->discoveredPeripherals)
        {
            if ([device.name isEqual:deviceName])
            {
                deviceFound = YES;
                [self  connectToDevice:device
                           withOptions:nil];
                break;
            }
        }
        
        if (!deviceFound)
            post("device with name %s not found", name);
    });
}

//------------------------------------------------------------------------------

- (void)disconnectFromFoundDevice: (int) deviceIndex
{
    dispatch_async(bleQueue, ^{
        CBPeripheral* device = [self getDeviceAtIndex:deviceIndex];
        if (device)
            [self->manager cancelPeripheralConnection:device];
    });
}

//------------------------------------------------------------------------------

- (void)disconnectFromDeviceWithUUID:(const char *)duuid
{
    dispatch_async(bleQueue, ^{
        NSUUID* deviceUUID = [self getValidUUID: [[NSString alloc] initWithUTF8String:duuid]];
        if(deviceUUID)
        {
            CBPeripheral* device = [self getPeriphralWithUUID: deviceUUID];
            if (device)
                [self->manager cancelPeripheralConnection:device];
            else
                post("Device %s not found", duuid);
        }
    });
}


//------------------------------------------------------------------------------

- (void) clearDicoveredPeripherals
{
    dispatch_async(bleQueue, ^{
        [self->servicesToScan removeAllObjects];
        [self->discoveredPeripherals removeAllObjects];
        [self->discoveredPeripheralsRSSIs removeAllObjects];
    });
}

//------------------------------------------------------------------------------

- (void)blacklistDevicesStillConnecting
{
    
}
//------------------------------------------------------------------------------
- (void) getRssiOfFoundDevice: (int) deviceIndex
{
    dispatch_async(bleQueue, ^{
        CBPeripheral* device = [self getDeviceAtIndex:deviceIndex];
        if (device)
            [device readRSSI];
    });
}

//------------------------------------------------------------------------------

- (void)setRssiSensitivity:(int)newRSSISensitivity
{
    dispatch_async(bleQueue, ^{
        self->rssiSensitivity = newRSSISensitivity;
    });
}

//------------------------------------------------------------------------------

- (void)setIgnoreiPhone:(BOOL)shouldIgnore
{
    dispatch_async(bleQueue, ^{
        self->ignoreiPhone = shouldIgnore;
    });
}

//------------------------------------------------------------------------------
- (void)setMaxObjectRef: (MaxExternalObject *) extMaxObjectRef
{
    maxObjectRef = extMaxObjectRef;
}

//------------------------------------------------------------------------------

- (void)setReporting: (BOOL) reportingMode
{
    dispatch_async(bleQueue, ^{
        self->shouldReport = reportingMode;
    });
}

//------------------------------------------------------------------------------

- (void)getFoundDeviceList
{
    dispatch_async(bleQueue, ^{
        for(CBPeripheral* device in self->discoveredPeripherals)
        {
            NSUInteger index = [self->discoveredPeripherals indexOfObject:device];
            NSNumber*  rssi  = self->discoveredPeripheralsRSSIs[index];
            if (self->shouldReport)
                post("%d,\tUUID: %s,\tname: %s,\tRSSI: %d\n",
                     index,
                     device.identifier.UUIDString.UTF8String,
                     device.name.UTF8String,
                     rssi.intValue);
            
            outputFoundDeviceList(self->maxObjectRef,
                                  index,
                                  device.identifier.UUIDString.UTF8String,
                                  (device.name) ? device.name.UTF8String : self->noNameString,
                                  rssi.intValue);
        }
    });
}

//------------------------------------------------------------------------------

- (BOOL)getDeviceUUIDatIndex:(int)deviceIndex
                      buffer:(char *)buffer
                  bufferSize:(size_t)bufferSize
{
    if (deviceIndex < 0 ||
        deviceIndex >= discoveredPeripherals.count ||
        buffer == NULL ||
        bufferSize == 0)
        return NO;
    
    CBPeripheral *device = discoveredPeripherals[deviceIndex];
    
    const char *uuid = device.identifier.UUIDString.UTF8String;
    
    size_t requiredSize = strlen(uuid) + 1;
    
    if (requiredSize > bufferSize)
        return NO;
    
    memcpy(buffer, uuid, requiredSize);
    
    return YES;
}

//------------------------------------------------------------------------------

- (int)getNumberOfDevices
{
    return (int)discoveredPeripherals.count;
}

//------------------------------------------------------------------------------

- (void)shouldKeepDeviceAtIndex:(int)i connectionAlive:(BOOL)shouldKeepAlive
{
    dispatch_async(bleQueue, ^{
        CBPeripheral* device = [self getDeviceAtIndex:i];
        
        if (!device)
            return;
        
    });
}

//------------------------------------------------------------------------------
#pragma mark Peripheral Methods

- (void) peripheral: (CBPeripheral *)peripheral
didDiscoverIncludedServicesForService:(CBService *)service
              error:(NSError *)error
{
    post("didDiscoverIncludedServicesForService");
}
//------------------------------------------------------------------------------
/// Invoked upon completion of a -[discoverServices:] request.
/// Discover available characteristics on interested services
- (void) peripheral: (CBPeripheral *)aPeripheral
didDiscoverServices: (NSError *)error
{
    if(error || (aPeripheral.services.count == 0))
    {
        post((error) ? error.localizedDescription.UTF8String : "No matching services found");
    }
    else
    {
        for (CBService *aService in aPeripheral.services)
        {
            [aPeripheral discoverCharacteristics: nil
                                      forService: aService];
        }
    }
}
//------------------------------------------------------------------------------
// Invoked upon completion of a -[discoverCharacteristics:forService:] request.
// Perform appropriate operations on interested characteristics
- (void) peripheral: (CBPeripheral *)aPeripheral didDiscoverCharacteristicsForService:(CBService *)service
              error: (NSError *)error
{
    if(error || (service.characteristics.count == 0))
    {
        post((error) ? error.localizedDescription.UTF8String : "No matching characteristics found");
    }
    else
    {
        for (CBCharacteristic *aChar in service.characteristics)
        {
            if (shouldReport)
                [self postCharacteristicDescription:aChar];
            
            CBPeripheral* device = aChar.service.peripheral;
            CBService* service = aChar.service;
            onCharacteristicDiscovery(maxObjectRef,
                                      device.identifier.UUIDString.UTF8String,
                                      service.UUID.UUIDString.UTF8String,
                                      aChar.UUID.UUIDString.UTF8String);
        }
    }
}
//------------------------------------------------------------------------------
- (void) peripheral:(CBPeripheral *)peripheral
didUpdateValueForDescriptor:(CBDescriptor *)descriptor
              error:(NSError *)error
{
    NSData* value = descriptor.value;
    post("%s(%s): %s",
         descriptor.UUID.description.UTF8String,
         descriptor.UUID.UUIDString.UTF8String,
         value.description.UTF8String);
}
//------------------------------------------------------------------------------
// Invoked upon completion of a -[readValueForCharacteristic:] request or on the reception of a notification/indication.
- (void) peripheral: (CBPeripheral *)aPeripheral
didUpdateValueForCharacteristic:(CBCharacteristic *)characteristic
              error:(NSError *)error
{
    if(!error)
    {
        if(characteristic.isNotifying)
        {
            onNotificationRead(maxObjectRef,
                               aPeripheral.identifier.UUIDString.UTF8String,
                               characteristic.service.UUID.UUIDString.UTF8String,
                               characteristic.UUID.UUIDString.UTF8String,
                               (uint8_t*)characteristic.value.bytes,
                               characteristic.value.length);
        }
        else
        {
            if(shouldReport)
                [self postCharacteristicDescription:characteristic];
            
            onCharacteristicRead(maxObjectRef,
                                 aPeripheral.identifier.UUIDString.UTF8String,
                                 characteristic.service.UUID.UUIDString.UTF8String,
                                 characteristic.UUID.UUIDString.UTF8String,
                                 (uint8_t*)characteristic.value.bytes,
                                 characteristic.value.length);
        }
        
    }
    else
    {
        post("Error Getting Characteristic %s\n",[[error localizedDescription] UTF8String]);
    }
}
//------------------------------------------------------------------------------
/// <#Description#>
/// @param characteristic <#characteristic description#>
- (NSString*) getCharacteristicPropertiesDescription:(CBCharacteristic *)characteristic
{
    NSMutableArray* properties = [[NSMutableArray alloc] init];
    
    if (characteristic.properties & CBCharacteristicPropertyBroadcast)
        [properties addObject:@"Broadcast"];
    if (characteristic.properties & CBCharacteristicPropertyRead)
        [properties addObject:@"Read"];
    if (characteristic.properties & CBCharacteristicPropertyWriteWithoutResponse)
        [properties addObject:@"Write Without Response"];
    if (characteristic.properties & CBCharacteristicPropertyWrite)
        [properties addObject:@"Write"];
    if (characteristic.properties & CBCharacteristicPropertyNotify)
        [properties addObject:@"Notify"];
    if (characteristic.properties & CBCharacteristicPropertyIndicate)
        [properties addObject:@"Indicate"];
    if (characteristic.properties & CBCharacteristicPropertyAuthenticatedSignedWrites)
        [properties addObject:@"SignedWrites"];
    if (characteristic.properties & CBCharacteristicPropertyExtendedProperties)
        [properties addObject:@"ExtendedProperties"];
    if (characteristic.properties & CBCharacteristicPropertyNotifyEncryptionRequired)
        [properties addObject:@"NotifyEncryptionRequired"];
    if (characteristic.properties & CBCharacteristicPropertyIndicateEncryptionRequired)
        [properties addObject:@"IndicateEncryptionRequired"];
    
    NSMutableString* propertiesDescription = [[NSMutableString alloc] initWithString:@""];
    
    for (NSString* property in properties)
    {
        [propertiesDescription appendString:property];
        if(!(property == properties.lastObject))
            [propertiesDescription appendString:@", "];
    }
    
    return [NSString stringWithString: propertiesDescription];
}
//------------------------------------------------------------------------------
/// <#Description#>
/// @param characteristic <#characteristic description#>
- (void) postCharacteristicDescription: (CBCharacteristic *)characteristic
{
    NSString* valueString = nil;
    if (characteristic.value)
    {
        if([characteristic.UUID.description containsString:@"String"] || [characteristic.UUID.description containsString:@"Name"])
            valueString = [[NSString alloc] initWithData:characteristic.value
                                                encoding:NSUTF8StringEncoding];
        else if ([characteristic.UUID.UUIDString isEqual:@"2A19"])
            valueString = [NSString stringWithFormat:@"%d", *(int*)characteristic.value.bytes];
        else
            valueString = characteristic.value.description;
    }
    
    NSString* propertiesDescription = [self getCharacteristicPropertiesDescription:characteristic];
    
    CBPeripheral* device = characteristic.service.peripheral;
    CBService* service = characteristic.service;
    
    post("Device: %s Service (%s) %s Char: (%s) %s: Value: %s Properties: %s",
         device.identifier.UUIDString.UTF8String,
         service.UUID.UUIDString.UTF8String,
         ((service.UUID.UUIDString.length == 4) ?
          service.UUID.description.UTF8String : ""),
         characteristic.UUID.UUIDString.UTF8String,
         ((characteristic.UUID.UUIDString.length == 4) ?
          characteristic.UUID.description.UTF8String : ""),
         valueString.UTF8String,
         propertiesDescription.UTF8String);
}

//------------------------------------------------------------------------------
- (void) peripheral: (CBPeripheral *)peripheral
didDiscoverDescriptorsForCharacteristic:(CBCharacteristic *)characteristic
              error:(NSError *)error
{
    if (error)
        return;
    
    for (CBDescriptor *descriptor in characteristic.descriptors)
    {
        [peripheral readValueForDescriptor:descriptor];
    }
}
//------------------------------------------------------------------------------
- (void) peripheral: (CBPeripheral *)peripheral
didUpdateNotificationStateForCharacteristic:(CBCharacteristic *)characteristic
              error:(NSError *)error
{
    if (error)
        post(error.localizedDescription.UTF8String);
}

//------------------------------------------------------------------------------

- (void) peripheral: (CBPeripheral *)peripheral
  didModifyServices: (NSArray<CBService *> *)invalidatedServices
{
    post("Service Modified\n");
    [manager cancelPeripheralConnection:peripheral];
}

//------------------------------------------------------------------------------

- (void) peripheral:(CBPeripheral *)peripheral
        didReadRSSI:(NSNumber *)RSSI
              error:(NSError *)error
{
    NSUInteger deviceIndex = [discoveredPeripherals indexOfObject:peripheral];
    if(deviceIndex != NSNotFound)
        discoveredPeripheralsRSSIs[deviceIndex] = RSSI;
    
    onRSSIRead(maxObjectRef,
               peripheral.identifier.UUIDString.UTF8String,
               RSSI.intValue);
}

//------------------------------------------------------------------------------
- (void)            peripheral:(CBPeripheral *)peripheral
didWriteValueForCharacteristic:(CBCharacteristic *)characteristic
                         error:(NSError *)error
{
    
    if(error)
        post("Couldn't write to %s: %s",
             characteristic.UUID.UUIDString.UTF8String,
             [[error localizedDescription] UTF8String]);
    else
        if (shouldReport)
            post("Success Writing to %s", characteristic.UUID.UUIDString.UTF8String);
    
}

//------------------------------------------------------------------------------
- (void)connectToDevice: (CBPeripheral*) device
            withOptions: (NSDictionary<NSString *,id> *) options
{
    if (!device)
    {
        post("Device does not exist");
        return;
    }
    
    if ((device.state == CBPeripheralStateConnected ||
         device.state == CBPeripheralStateConnecting) && ![device services])
        [device discoverServices:nil];
    
    post("Connecting to %s", device.identifier.UUIDString.UTF8String);
    
    
    [manager connectPeripheral:device
                       options:options];
    
}
//------------------------------------------------------------------------------
/// blacklist a specific device so that it is no longer discovered and no longer possible to accept a connection
/// this method will update the found device list.
/// @param device device to blacklist
- (void)blacklistDevice: (CBPeripheral*) device
{
}

//------------------------------------------------------------------------------
#pragma mark Main Peripheral Interface

- (void)readCharacteristic:(const char *)cuuid
                 OfService:(const char *)suuid
          ofDeviceWithUUID:(const char *)duuid
{
    CBUUID* serviceUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:suuid]];
    CBUUID* charUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:cuuid]];
    NSUUID* deviceUUID = [self getValidUUID: [[NSString alloc] initWithUTF8String:duuid]];
    
    if (!deviceUUID) {
        post("Invalid device UUID %s\n", duuid);
        return;
    }
    
    if (!serviceUUID) {
        post("Invalid service UUID %s\n", suuid);
        return;
    }
    
    if (!charUUID) {
        post("Invalid characteristic UUID %s\n", cuuid);
        return;
    }
    
    dispatch_async(bleQueue, ^{
        
        CBPeripheral* device = [self getPeriphralWithUUID: deviceUUID];
        
        if(!device)
            return;
        
        void (^callback)(void) = ^{
            CBCharacteristic* characteristic = [device getCharacteristicWithUUID:charUUID
                                                              forServiceWithUUID:serviceUUID];
            if(characteristic)
                [device readValueForCharacteristic:characteristic];
        };
        
        [self enqueueCallback:callback
                forPeripheral:device];
        
    });
}

//------------------------------------------------------------------------------

- (void)readCharacteristic:(const char *)cuuid
                 OfService:(const char *)suuid
           ofDeviceAtIndex:(int)i
{
    CBUUID* serviceUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:suuid]];
    CBUUID* charUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:cuuid]];
    
    if (!serviceUUID) {
        post("Invalid service UUID %s\n", suuid);
        return;
    }
    
    if (!charUUID) {
        post("Invalid characteristic UUID %s\n", cuuid);
        return;
    }
    
    dispatch_async(bleQueue, ^{
        CBPeripheral* device = [self getDeviceAtIndex:i];
        
        if (!device)
            return;
        
        
        void (^callback)(void) = ^{
            CBCharacteristic* characteristic = [device getCharacteristicWithUUID:charUUID
                                                              forServiceWithUUID:serviceUUID];
            
            post("Read Callback Device UUID %s", device.identifier.UUIDString.UTF8String);
            if(characteristic)
                [device readValueForCharacteristic:characteristic];
        };
        
        [self enqueueCallback:callback forPeripheral:device];
    });
}

//------------------------------------------------------------------------------

- (void)readAllCharacteristicsOfDeviceWithUUID:(const char*)duuid
{
    dispatch_async(bleQueue, ^{
        
        NSUUID* deviceUUID = [self getValidUUID: [[NSString alloc] initWithUTF8String:duuid]];
        
        if(!deviceUUID)
        {
            post("Invalid device UUID %s", duuid);
            return;
        }
        
        CBPeripheral* device = [self getPeriphralWithUUID: deviceUUID];
        
        if (!device)
        {
            post("Invalid device UUID %s", duuid);
            return;
        }
        
        [self readAllCharacteristicsOfDevice:device];
    });
}

//------------------------------------------------------------------------------

- (void)readAllCharacteristicsOfDeviceAtIndex:(int)i
{
    dispatch_async(bleQueue, ^{
        CBPeripheral* device = [self getDeviceAtIndex:i];
        if (!device)
        {
            post("Invalid device to read at index %d", i);
            return;
        }
        
        [self readAllCharacteristicsOfDevice:device];
    });
}


- (void)readAllCharacteristicsOfDevice:(CBPeripheral*) device
{
    void (^callback)(void) = ^{
        for (CBService* service in [device services])
        {
            for (CBCharacteristic* characteristic in [service characteristics])
            {
                if (characteristic.properties & CBCharacteristicPropertyRead)
                    [device readValueForCharacteristic:characteristic];
            }
        }
        if(![device services] && self->shouldReport)
        {
            post("No Services Available. Discovering Services for device UUID %s", device.identifier.UUIDString.UTF8String);
            [device discoverServices:nil];
        }
    };
    [self enqueueCallback:callback forPeripheral:device];
    
}

//------------------------------------------------------------------------------

- (void)subscribeToCharacteristic:(const char *)cuuid
                        OfService:(const char *)suuid
                 ofDeviceWithUUID:(const char *)duuid
                  shouldSubscribe:(BOOL)subscriptionStatus
{
    CBUUID* serviceUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:suuid]];
    CBUUID* charUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:cuuid]];
    NSUUID* deviceUUID = [self getValidUUID: [[NSString alloc] initWithUTF8String:duuid]];
    
    if (!deviceUUID) {
        post("Invalid device UUID %s\n", duuid);
        return;
    }
    
    if (!serviceUUID) {
        post("Invalid service UUID %s\n", suuid);
        return;
    }
    
    if (!charUUID) {
        post("Invalid characteristic UUID %s\n", cuuid);
        return;
    }
    
    dispatch_async(bleQueue, ^{
        BOOL shouldSubscribe = subscriptionStatus;
        
        
        
        CBPeripheral* device = [self getPeriphralWithUUID: deviceUUID];
        
        if (!device)
        {
            post("Invalid device UUID %s", duuid);
            return;
        }
        
        void (^callback)(void) = ^{
            
            CBCharacteristic* characteristic = [device getCharacteristicWithUUID:charUUID
                                                              forServiceWithUUID:serviceUUID];
            if(characteristic)
            {
                post("%s %s: %s\n",
                     (shouldSubscribe) ? "Subscribe to" : "Unsubscribe from",
                     serviceUUID.UUIDString.UTF8String,
                     charUUID.UUIDString.UTF8String);
                
                [device setNotifyValue:shouldSubscribe
                     forCharacteristic:characteristic];
                
            }
        };
        
        [self enqueueCallback:callback forPeripheral:device];
        
        
    });
}


- (void)subscribeToCharacteristic:(const char *)cuuid
                        OfService:(const char *)suuid
                  ofDeviceAtIndex:(int)i
                  shouldSubscribe:(BOOL)shouldSubscribe
{
    
    CBUUID* serviceUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:suuid]];
    CBUUID* charUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:cuuid]];
    
    if (!serviceUUID) {
        post("Invalid service UUID %s\n", suuid);
        return;
    }
    
    if (!charUUID) {
        post("Invalid characteristic UUID %s\n", cuuid);
        return;
    }
    
    dispatch_async(bleQueue, ^{
        
        CBPeripheral* device = [self getDeviceAtIndex:i];
        if (!device)
            return;
        
        void (^callback)(void) = ^{
            CBCharacteristic* characteristic = [device getCharacteristicWithUUID:charUUID
                                                              forServiceWithUUID:serviceUUID];
            if(!characteristic)
                return;
            
            post("%s %s: %s\n",
                 (shouldSubscribe) ? "Subscribe to" : "Unsubscribe from",
                 serviceUUID.UUIDString.UTF8String,
                 charUUID.UUIDString.UTF8String);
            
            [device setNotifyValue:shouldSubscribe
                 forCharacteristic:characteristic];
            
        };
        
        [self enqueueCallback:callback
                forPeripheral:device];
        
    });
}

//------------------------------------------------------------------------------

- (void)writeToCharacteristic: (const char*) cuuid
                    OfService: (const char*) suuid
             ofDeviceWithUUID: (const char*) duuid
                    withBytes: (void*)  values
                     ofLength: (size_t) numBytes
{
    if (!values && numBytes > 0)
          return;
    
    NSData* dataToWrite = [[NSData alloc] initWithBytes:values
                                                 length:numBytes];
    
    CBUUID* serviceUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:suuid]];
    CBUUID* charUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:cuuid]];
    NSUUID* deviceUUID = [self getValidUUID: [[NSString alloc] initWithUTF8String:duuid]];
    
    if (!deviceUUID) {
        post("Invalid device UUID %s\n", duuid);
        return;
    }
    
    if (!serviceUUID) {
        post("Invalid service UUID %s\n", suuid);
        return;
    }
    
    if (!charUUID) {
        post("Invalid characteristic UUID %s\n", cuuid);
        return;
    }
    
    dispatch_async(bleQueue, ^{
        
        
        CBPeripheral* device = [self getPeriphralWithUUID: deviceUUID];
        
        if (!device)
        {
            post("Invalid device UUID %s", duuid);
            return;
        }
        
        void (^callback)(void) = ^{
            [self writeToCharacteristic:charUUID
                              OfService:serviceUUID
                          OfFoundDevice:device
                               withData:dataToWrite];
        };
        
        [self enqueueCallback:callback
                forPeripheral:device];
        
    });
}

//------------------------------------------------------------------------------

- (void)writeToCharacteristic: (const char*) cuuid
                    OfService: (const char*) suuid
                OfFoundDevice: (int)    i
                    withBytes: (void*)  values
                     ofLength: (size_t) numBytes
{
    if (!values && numBytes > 0)
          return;
    
    NSData* dataToWrite = [[NSData alloc] initWithBytes:values
                                                         length:numBytes];
    
    CBUUID* serviceUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:suuid]];
    CBUUID* charUUID = [self getValidCBUUID:[[NSString alloc] initWithUTF8String:cuuid]];
    
    if (!serviceUUID) {
        post("Invalid service UUID %s\n", suuid);
        return;
    }
    
    if (!charUUID) {
        post("Invalid characteristic UUID %s\n", cuuid);
        return;
    }
    
    dispatch_async(bleQueue, ^{
        
        CBPeripheral* device = [self getDeviceAtIndex:i];
        
        
        if (!device)
            return;
        
        
        void (^callback)(void) = ^{
            [self writeToCharacteristic:charUUID
                              OfService:serviceUUID
                          OfFoundDevice:device
                               withData:dataToWrite];
        };
        
        
        [self enqueueCallback:callback
                forPeripheral:device];
    });
}

//------------------------------------------------------------------------------

- (void)writeToCharacteristic: (CBUUID*) cuuid
                    OfService: (CBUUID*) suuid
                OfFoundDevice: (CBPeripheral*) device
                     withData: (NSData*)  data

{
    CBCharacteristic* characteristic = [device getCharacteristicWithUUID:cuuid
                                                      forServiceWithUUID:suuid];
    if(!characteristic)
        return;
    
    if(characteristic.properties & CBCharacteristicPropertyWriteWithoutResponse)
        [device writeValue:data
         forCharacteristic:characteristic
                      type:CBCharacteristicWriteWithoutResponse];
    else if(characteristic.properties & CBCharacteristicPropertyWrite)
        [device writeValue:data
         forCharacteristic:characteristic
                      type:CBCharacteristicWriteWithResponse];
    else
        post("Unable to Write to Chracteritic %s", cuuid.UUIDString.UTF8String);
    
}




//------------------------------------------------------------------------------
#pragma mark Sanity Checking

-(NSUUID*)getValidUUID : (NSString *)UUIDString
{
    NSUUID* validUUID = [[NSUUID alloc] initWithUUIDString: UUIDString];
    if(!validUUID)
        post("%s is not a valid UUID", UUIDString.UTF8String);
    
    return validUUID;
}

-(CBUUID*)getValidCBUUID : (NSString *)UUIDString
{
    CBUUID* validCBUUID = nil;
    
    @try {
        validCBUUID = [CBUUID UUIDWithString:UUIDString];
    } @catch (NSException *exception) {
        post("%s is not a valid UUID", UUIDString.UTF8String);
    }
    
    return validCBUUID;
}

//------------------------------------------------------------------------------

-(CBPeripheral*)getDeviceAtIndex: (int) i
{
    if (i < 0 || i >= discoveredPeripherals.count)
    {
        post("Index %d is out of range", i);
        return nil;
    }
    return discoveredPeripherals[i];
}

-(NSUInteger)getIndexOfDevice: (CBPeripheral*) device
{
    return [discoveredPeripherals indexOfObject:device];
}

//------------------------------------------------------------------------------

-(CBPeripheral*) getDeviceWithUUID: (NSUUID*)deviceUUID
{
    return [self getPeriphralWithUUID:deviceUUID];
}

-(CBPeripheral*) getPeriphralWithUUID: (NSUUID*)peripheralUUID
{
    for (int i = 0; i < discoveredPeripherals.count; i++)
    {
        if ([discoveredPeripherals[i].identifier isEqual:peripheralUUID])
            return discoveredPeripherals[i];
    }
    post("Device %s not found", peripheralUUID.UUIDString.UTF8String);
    return nil;
}
//------------------------------------------------------------------------------

- (void)enqueueCallback:(void (^)(void))callback
          forPeripheral:(CBPeripheral *)device
{
    if (!callback || !device)
        return;
    
    if (device.state != CBPeripheralStateConnected) {
        NSUUID *identifier = device.identifier;
        
        NSMutableArray *callbacks = pendingCallbacks[identifier];
        
        if (!callbacks) {
            callbacks = [NSMutableArray array];
            pendingCallbacks[identifier] = callbacks;
        }
        
        [callbacks addObject:[callback copy]];
        
        [self->manager connectPeripheral:device options:nil];
        return;
    }
    
    callback();
}

//- (const char *)getDeviceUUIDatIndex:(int)deviceIndex {
//}

@end
