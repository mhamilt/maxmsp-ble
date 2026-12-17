//
//  CBPeripheral+utility.m
//  max-ble
//
//  Created by mhamilt7 on 12/02/2022.
//

#import "CBPeripheral+PeripheralUtility.h"
#import <objc/runtime.h>

@implementation CBPeripheral (PeripheralUtility)

static char discoveryQueueKey;

-(NSMutableArray<NSArray*>*) discoveryQueue
{
    NSMutableArray *queue =
        objc_getAssociatedObject(self, &discoveryQueueKey);

    if (!queue)
    {
        queue = [NSMutableArray array];

        objc_setAssociatedObject(
            self,
            &discoveryQueueKey,
            queue,
            OBJC_ASSOCIATION_RETAIN_NONATOMIC
        );
    }

    return queue;
}

-(void) enqueueDiscoveryRequest:(NSArray*)request
{
    [[self discoveryQueue] addObject:request];
}

-(NSArray*) dequeueDiscoveryRequest
{
    NSMutableArray *queue = [self discoveryQueue];

    if (queue.count == 0)
        return nil;

    NSArray *request = queue.firstObject;
    [queue removeObjectAtIndex:0];

    return request;
}

- (CBService *)getServiceWithUUID:(CBUUID *)serviceUUID
{
    if (!serviceUUID)
        return nil;
    
    for (CBService* service in [self services])
    {
        if ([service.UUID isEqual:serviceUUID])
            return service;
    }
    post("Could not find service %s", serviceUUID.UUIDString.UTF8String);
    return nil;
}

-(CBCharacteristic*) getCharacteristicWithUUID:(CBUUID*) characteristicUUID
                                    forService:(CBService *)service

{
    if (!characteristicUUID || !service)
        return nil;
    
    for (CBCharacteristic* characteristic in [service characteristics])
    {
        if ([characteristic.UUID isEqual:characteristicUUID])
            return characteristic;
    }
    post("Could not find characteristic %s", characteristicUUID.UUIDString.UTF8String);
    return nil;
}

-(CBCharacteristic*) getCharacteristicWithUUID:(CBUUID*)characteristicUUID
                            forServiceWithUUID:(CBUUID*)serviceUUID

{
    CBService* service = [self getServiceWithUUID:serviceUUID];
    
    if(!service)
        return nil;
    
    return[self getCharacteristicWithUUID:characteristicUUID
                               forService:service];
}

@end
