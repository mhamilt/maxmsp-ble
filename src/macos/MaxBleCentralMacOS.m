/*
 C Bridge for CoreBluetooth Central on macOS maxBLECentralMacOS.m
 */

#import "../common/MaxBleCentral.h"
//------------------------------------------------------------------------------

MaxBleCentral* newBleCentralC(void)
{
    return CFBridgingRetain([MacosBleCentral new]);
}

void bleCentralCScan(MaxBleCentral *t)
{
    [(__bridge MacosBleCentral *)t scan];
}

void bleCentralCStopScan(MaxBleCentral *t)
{
    [(__bridge MacosBleCentral *)t stop];
}

void bleCentralCSniffScan(MaxBleCentral *t)
{
    [(__bridge MacosBleCentral *)t sniff];
}

//------------------------------------------------------------------------------
void bleCentralCConnectToFoundDevice (MaxBleCentral *t, int deviceIndex)
{
    [(__bridge MacosBleCentral *)t connectToFoundDevice: deviceIndex];
}

void bleCentralCConnectToDeviceWithUUID (MaxBleCentral *t, const char *uuid)
{
    [(__bridge MacosBleCentral *)t connectToDeviceWithUUID: uuid];
}

void bleCentralCConnectToDeviceWithName (MaxBleCentral *t, const char *name)
{
    [(__bridge MacosBleCentral *)t connectToDeviceWithName:name];
}

void bleCentralCDisconnectFromFoundDevice    (MaxBleCentral *t, int deviceIndex)
{
    [(__bridge MacosBleCentral *)t disconnectFromFoundDevice:deviceIndex];
}

void bleCentralCDisconnectFromDeviceWithUUID (MaxBleCentral *t, const char *uuid)
{
    [(__bridge MacosBleCentral *)t disconnectFromDeviceWithUUID:uuid];
}

void bleCentralCClearDiscovered (MaxBleCentral *t)
{
    [(__bridge MacosBleCentral *)t clearDicoveredPeripherals];
}
//------------------------------------------------------------------------------
void bleCentralCRelease(MaxBleCentral *t)
{
    CFRelease(t);
}
//------------------------------------------------------------------------------

void bleCentralCSetMaxObjRef(MaxBleCentral* t, MaxExternalObject* maxObjRef)
{
    [(__bridge MacosBleCentral *)t setMaxObjectRef:maxObjRef];
}

void bleCentralCGetDeviceList (MaxBleCentral *t)
{
    [(__bridge MacosBleCentral *)t getFoundDeviceList];
}

bool bleCentralCGetDeviceUUID (MaxBleCentral *t, int deviceIndex, char* buffer, size_t bufferSize)
{
    return [(__bridge MacosBleCentral *)t getDeviceUUIDatIndex:deviceIndex];
}

int bleCentralCGetNumberOfDevices(MaxBleCentral *t)
{
    return [(__bridge MacosBleCentral *)t getNumberOfDevices];
}

void bleCentralCSetRSSISensitity(MaxBleCentral *t, int rssiLimit)
{
    [(__bridge MacosBleCentral *)t setRssiSensitivity:rssiLimit]  ;
}

void bleCentralCGetRssi (MaxBleCentral *t, int deviceIndex)
{
    [(__bridge MacosBleCentral *)t getRssiOfFoundDevice:deviceIndex];
}

void bleCentralCSetReporting (MaxBleCentral *t, bool shouldReport)
{
    [(__bridge MacosBleCentral *)t setReporting:shouldReport];
}

void bleCentralCShouldKeepDeviceAtIndexAlive(MaxBleCentral *t, int deviceIndex, bool shouldKeepAlive)
{
    [(__bridge MacosBleCentral *)t shouldKeepDeviceAtIndex:deviceIndex
                                           connectionAlive:shouldKeepAlive];
}

void bleCentralCReadCharacteristicWithDeviceAtIndex (MaxBleCentral *t, int deviceIndex, const char *suuid, const char *cuuid)
{
    [(__bridge MacosBleCentral *)t readCharacteristic:cuuid
                                            OfService:suuid
                                      ofDeviceAtIndex:deviceIndex];
}

void bleCentralCReadCharacteristicWithDeviceUUID (MaxBleCentral *t, const char* duuid, const char *suuid, const char *cuuid)
{
    [(__bridge MacosBleCentral *)t readCharacteristic:cuuid
                                            OfService:suuid
                                     ofDeviceWithUUID:duuid];
}

void bleCentralCReadAllCharacteristicWithDeviceUUID (MaxBleCentral *t, const char *duuid)
{
    [(__bridge MacosBleCentral *)t readAllCharacteristicsOfDeviceWithUUID: duuid];
}

void bleCentralCReadAllCharacteristicWithDeviceAtIndex (MaxBleCentral *t, int deviceIndex)
{
    [(__bridge MacosBleCentral *)t readAllCharacteristicsOfDeviceAtIndex: deviceIndex];
}

void bleCentralCSubscribeToCharacteristic (MaxBleCentral *t, int deviceIndex, const char* suuid, const char* cuuid)
{
    [(__bridge MacosBleCentral *)t subscribeToCharacteristic:cuuid
                                                   OfService:suuid
                                             ofDeviceAtIndex:deviceIndex
                                             shouldSubscribe:YES];
}

void bleCentralCSubscribeToCharacteristicWithDeviceUUID (MaxBleCentral *t, const char* duuid, const char* suuid, const char* cuuid)
{
    [(__bridge MacosBleCentral *)t subscribeToCharacteristic:cuuid
                                                   OfService:suuid
                                            ofDeviceWithUUID:duuid
                                             shouldSubscribe:YES];
}

void bleCentralCUnsubscribeToCharacteristic (MaxBleCentral *t, int deviceIndex, const char *suuid, const char *cuuid)
{
    [(__bridge MacosBleCentral *)t subscribeToCharacteristic:cuuid
                                                   OfService:suuid
                                             ofDeviceAtIndex:deviceIndex
                                             shouldSubscribe:NO];
}

void bleCentralCUnsubscribeToCharacteristicWithDeviceUUID (MaxBleCentral *t, const char* duuid, const char* suuid, const char* cuuid)
{
    [(__bridge MacosBleCentral *)t subscribeToCharacteristic:cuuid
                                                   OfService:suuid
                                            ofDeviceWithUUID:duuid
                                             shouldSubscribe:NO];
}


void bleCentralCSetRSSIScanThreshold (MaxBleCentral *t, int rssi)
{
    
    [(__bridge MacosBleCentral *)t setRssiSensitivity: abs(rssi)];
}

void bleCentralCSetIgnoreiPhone (MaxBleCentral *t, bool shouldIgnore)
{
    [(__bridge MacosBleCentral *)t setIgnoreiPhone: shouldIgnore];
}

void bleCentralCScanForServices (MaxBleCentral *t, t_atom* argv, long argc)
{
    [(__bridge MacosBleCentral *)t scanForService:argv count:argc];
}

bool bleCentralCWriteToCharactaristic (MaxBleCentral *t, t_atom* argv, long argc)
{
    const char* suuid = atom_getsym(argv + 1)->s_name;
    const char* cuuid = atom_getsym(argv + 2)->s_name;
    
    size_t numBytes = 0;
    
    for (int i = 3; i < argc; i++)
    {
        switch (atom_gettype(argv + i)) {
#if defined(MAXMSP)
            case A_LONG:
                if(!(atom_getlong(argv + i) >> 8))
                    numBytes += sizeof(uint8_t);
                else if(!(atom_getlong(argv + i) >> 16))
                    numBytes += sizeof(int16_t);
                else
                    numBytes += sizeof(int);
                break;
#endif
            case A_FLOAT:
                numBytes += sizeof(float);
                break;
            case A_SYM:
                numBytes += strlen(atom_getsym(argv + i)->s_name);
                break;
            default:
                break;
        }
    }
    
    if (numBytes == 0)
    {
        post("No data to write");
        return false;
    }
    
    void* bytes = malloc(numBytes);
    
    if(!bytes){
        post("Failed to allocate memory for write");
        return false;
    }
    
    numBytes = 0;
    
    for (int i = 3; i < argc; i++)
    {
        if(atom_gettype(argv + i) == A_SYM)
        {
            memcpy((uint8_t*)(bytes) + numBytes,
                   atom_getsym(argv + i)->s_name,
                   strlen(atom_getsym(argv + i)->s_name));
            numBytes += strlen(atom_getsym(argv + i)->s_name);
        }
        else if(atom_gettype(argv + i) == A_FLOAT)
        {
            float floatValue = atom_getfloat(argv + i);
            memcpy((uint8_t*)(bytes) + numBytes, &floatValue, sizeof(float));
            numBytes += sizeof(float);
        }
        else if(atom_gettype(argv + i) == A_LONG)
        {
            if(!(atom_getlong(argv + i) >> 8))
            {
                uint8_t value = (uint8_t)atom_getlong(argv + i);
                memcpy((uint8_t*)(bytes) + numBytes, &value, sizeof(uint8_t));
                numBytes += sizeof(uint8_t);
            }
            else if(!(atom_getlong(argv + i) >> 16))
            {
                int16_t value = (int16_t)atom_getlong(argv + i);
                memcpy((uint8_t*)(bytes) + numBytes, &value, sizeof(int16_t));
                numBytes += sizeof(int16_t);
            }
            else
            {
                int value = (int)atom_getlong(argv + i);
                memcpy((uint8_t*)(bytes) + numBytes, &value, sizeof(int));
                numBytes += sizeof(int);
            }
        }
    }
    
    if(atom_gettype(argv) == A_SYM)
    {
        t_symbol* duuid = atom_getsym(argv);
        
        [(__bridge  MacosBleCentral *)t writeToCharacteristic: cuuid
                                                    OfService: suuid
                                             ofDeviceWithUUID: duuid->s_name
                                                    withBytes: bytes
                                                     ofLength: numBytes];
    }
    else if (atom_gettype(argv) == A_LONG)
    {
        int deviceIndex = (int)atom_getlong(argv);
        
        [(__bridge  MacosBleCentral *)t writeToCharacteristic: cuuid
                                                    OfService: suuid
                                                OfFoundDevice: deviceIndex
                                                    withBytes: bytes
                                                     ofLength: numBytes];
    }
    free(bytes);
    
    return true;
}

void bleCentralCBlacklistStalledDevices (MaxBleCentral *t)
{
    [(__bridge MacosBleCentral *)t blacklistDevicesStillConnecting];
}
