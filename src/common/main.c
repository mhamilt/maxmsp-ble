/*
 * max-ble: A MAXMSP BLE Object
 */
//------------------------------------------------------------------------------
#include <objc/runtime.h>
#include <objc/message.h>
#include "max_pd.h"
#include "MaxObject.h"
#include "MaxBleCentral.h"
#include "SwitchString.h"

//------------------------------------------------------------------------------
void* myExternClass;
extern void bleCentralCTest(void);
//------------------------------------------------------------------------------
void* myExternalConstructor()
{    
    MaxExternalObject* maxObjectPtr = (MaxExternalObject*)object_alloc(myExternClass);
    maxObjectPtr->bleCentral = newBleCentralC();
    bleCentralCSetMaxObjRef(maxObjectPtr->bleCentral, maxObjectPtr);
    maxObjectPtr->maxListSize = 100;
    
    
    maxObjectPtr->characteristic_discovery_outlet5 = listout(maxObjectPtr);
    maxObjectPtr->device_discovery_outlet4 = listout(maxObjectPtr);
    maxObjectPtr->device_status_outlet3 = listout(maxObjectPtr);
    maxObjectPtr->notify_event_outlet2 = listout(maxObjectPtr);
    maxObjectPtr->read_event_outlet1 = listout(maxObjectPtr);

#if defined(MAXMSP)
    atom_alloc_array(maxObjectPtr->maxListSize,
                     &maxObjectPtr->listSize,
                     &maxObjectPtr->outputList,
                     &maxObjectPtr->listAllocSuccess);

#elif defined(PD)
    maxObjectPtr->listSize = maxObjectPtr->maxListSize;

    maxObjectPtr->outputList = (t_atom *)getbytes(maxObjectPtr->listSize * sizeof(t_atom));

    if (maxObjectPtr->outputList)
    {
        maxObjectPtr->listAllocSuccess = 1;
    }
    else
    {
        maxObjectPtr->listSize = 0;
        maxObjectPtr->listAllocSuccess = 0;
    }
    
    
#endif

    return maxObjectPtr;
}
//------------------------------------------------------------------------------
void myExternDestructor(MaxExternalObject* maxObjectPtr)
{
    bleCentralCRelease(maxObjectPtr->bleCentral);
    if (maxObjectPtr->outputList)
    {
#ifdef MAXMSP
        sysmem_freeptr(maxObjectPtr->outputList);
#elif defined(PD)
        freebytes(
                  maxObjectPtr->outputList,
                  maxObjectPtr->listSize * sizeof(t_atom)
                  );
#endif
        maxObjectPtr->outputList = NULL;
        maxObjectPtr->listSize = 0;
    }
}
//------------------------------------------------------------------------------
void onBang(MaxExternalObject* maxObjectPtr)
{
    post("bang");
}

/// If any message is recieved an we have not already dealt with it
/// @param maxObjectPtr object pointer
/// @param s message selector contains the text of a message and a pointer to the message object
/// @param argc number of atoms in the argv array
/// @param argv array of atoms holding the arguments.
void onAnyMessage(MaxExternalObject* maxObjectPtr, t_symbol *s, long argc, t_atom *argv)
{
    
    post("anymessage: %s",s->s_name);
    switchs(s)
    {
        //----------------------------------------------------------------------
        cases("blacklist")
        bleCentralCBlacklistStalledDevices(maxObjectPtr->bleCentral);
        break;
        //----------------------------------------------------------------------
        cases("clear")
        bleCentralCClearDiscovered(maxObjectPtr->bleCentral);
        break;
        //----------------------------------------------------------------------
        cases("connect")
        if (argc == 1)
        {
            switch (atom_gettype(argv))
            {
                case A_LONG:
                    bleCentralCConnectToFoundDevice(maxObjectPtr->bleCentral, (int)atom_getlong(argv));
                    break;
                case A_SYM:
                    bleCentralCConnectToDeviceWithUUID(maxObjectPtr->bleCentral,
                                                       atom_getsym(argv)->s_name);
                    break;
            }
        }
        else if (argc >= 2)
        {
            switchs(atom_getsym(argv))
            {
                cases("service")
                break;
                cases("name")
                bleCentralCConnectToDeviceWithName(maxObjectPtr->bleCentral, atom_getsym(argv + 1)->s_name);
                break;
            }switchs_end
        }
        break;
        cases("disconnect") 
        if (argc == 1)
        {
            switch (atom_gettype(argv))
            {
                case A_LONG:
                    bleCentralCDisconnectFromFoundDevice(maxObjectPtr->bleCentral,
                                                         (int)atom_getlong(argv));
                    break;
                case A_SYM:
                    bleCentralCDisconnectFromDeviceWithUUID(maxObjectPtr->bleCentral,
                                                            atom_getsym(argv)->s_name);
                    break;
            }
        }
        //----------------------------------------------------------------------
        cases("filter")
        if (argc >= 1)
        {
            switchs(atom_getsym(argv))
            {
                cases("rssi")
                bleCentralCSetRSSIScanThreshold (maxObjectPtr->bleCentral,
                                                 (int)atom_getlong(argv + 1));
                break;
                cases("iphone")
                bleCentralCSetIgnoreiPhone(maxObjectPtr->bleCentral,
                                           (bool)atom_getlong(argv + 1));
                break;
            }switchs_end;
        }
        break;
        //----------------------------------------------------------------------
        cases("found")
        bleCentralCGetDeviceList(maxObjectPtr->bleCentral);
        break;
        cases("keep-alive")
        if (argc == 2 &&
            atom_gettype(argv + 0) == A_LONG &&
            atom_gettype(argv + 1) == A_LONG)
        {
        bleCentralCShouldKeepDeviceAtIndexAlive(maxObjectPtr->bleCentral,
                                                (int)atom_getlong(argv + 0),
                                                (int)atom_getlong(argv + 1));
        }
        break;
        //----------------------------------------------------------------------
        cases("read")
        if (argc == 1)
        {
            switch (atom_gettype(argv))
            {
                case A_LONG:                    
                    bleCentralCReadAllCharacteristicWithDeviceAtIndex(maxObjectPtr->bleCentral,
                                                                      (int)atom_getlong(argv));
                    break;
                case A_SYM:
                    bleCentralCReadAllCharacteristicWithDeviceUUID(maxObjectPtr->bleCentral,
                                                                   atom_getsym(argv)->s_name);
                    break;
            }
        }
        else if (argc == 3)
        {
            if(atom_gettype(argv + 0) == A_LONG
               && atom_gettype(argv + 1) == A_SYM
               && atom_gettype(argv + 2) == A_SYM)
                bleCentralCReadCharacteristicWithDeviceAtIndex(maxObjectPtr->bleCentral,
                                                               (int)atom_getlong(argv),
                                                               atom_getsym(argv + 1)->s_name,
                                                               atom_getsym(argv + 2)->s_name);
            if(atom_gettype(argv + 0) == A_SYM
               && atom_gettype(argv + 1) == A_SYM
               && atom_gettype(argv + 2) == A_SYM)
                bleCentralCReadCharacteristicWithDeviceUUID(maxObjectPtr->bleCentral,
                                                            atom_getsym(argv + 0)->s_name,
                                                            atom_getsym(argv + 1)->s_name,
                                                            atom_getsym(argv + 2)->s_name);
        }
        break;
        cases("report")
        if (argc == 1)
        {
            if (atom_gettype(argv) == A_LONG)
                bleCentralCSetReporting(maxObjectPtr->bleCentral,
                                        (bool)atom_getlong(argv));
        }
        break;
        //----------------------------------------------------------------------
        cases("scan")
        post("scan: %d", argc);
        
//        if (argc && atom_gettype(argv) == A_LONG && !atom_getlong(argv))
//            bleCentralCStopScan(maxObjectPtr->bleCentral);
//        else if (argc && atom_gettype(argv) == A_SYM)
//            bleCentralCScanForServices(maxObjectPtr->bleCentral,
//                                       argv,
//                                       argc);        
//        else
//        {
            post("bleCentralCScan");
            bleCentralCScan(maxObjectPtr->bleCentral);
            post("SCAN: AFTER CALL");
//        }
        break;
        //----------------------------------------------------------------------
        cases("stop")
        bleCentralCStopScan(maxObjectPtr->bleCentral);
        break;
        cases("sniff")
        bleCentralCSniffScan(maxObjectPtr->bleCentral);
        break;
        //----------------------------------------------------------------------
        cases("subscribe")
        if (argc == 3
            && (atom_gettype(argv + 0) == A_LONG || atom_gettype(argv + 0) == A_SYM)
            && atom_gettype(argv + 1) == A_SYM
            && atom_gettype(argv + 2) == A_SYM)
        {
            if(atom_gettype(argv + 0) == A_LONG)
            {
                bleCentralCSubscribeToCharacteristic(maxObjectPtr->bleCentral,
                                                     (int)atom_getlong(argv),
                                                     atom_getsym(argv + 1)->s_name,
                                                     atom_getsym(argv + 2)->s_name);
            }
            else
            {
                bleCentralCSubscribeToCharacteristicWithDeviceUUID(maxObjectPtr->bleCentral,
                                                                   atom_getsym(argv + 0)->s_name,
                                                                   atom_getsym(argv + 1)->s_name,
                                                                   atom_getsym(argv + 2)->s_name);
            }
        }
        break;
        //----------------------------------------------------------------------
        cases("unsubscribe")
        if (argc == 3
            && (atom_gettype(argv + 0) == A_LONG || atom_gettype(argv + 0) == A_SYM)
            && atom_gettype(argv + 1) == A_SYM
            && atom_gettype(argv + 2) == A_SYM)
        {
            if(atom_gettype(argv + 0) == A_LONG)
            {
                bleCentralCUnsubscribeToCharacteristic(maxObjectPtr->bleCentral,
                                                       (int)atom_getlong(argv),
                                                       atom_getsym(argv + 1)->s_name,
                                                       atom_getsym(argv + 2)->s_name);
            }
            else
            {
                bleCentralCUnsubscribeToCharacteristicWithDeviceUUID(maxObjectPtr->bleCentral,
                                                                     atom_getsym(argv + 0)->s_name,
                                                                     atom_getsym(argv + 1)->s_name,
                                                                     atom_getsym(argv + 2)->s_name);
            }
        }
        break;
        //----------------------------------------------------------------------
        cases("write")
        if (argc >= 3)
            bleCentralCWriteToCharactaristic (maxObjectPtr->bleCentral, argv, argc);
        break;
        //----------------------------------------------------------------------
        defaults
        post("This method was invoked by sending the ’%s’ message to this object.", s->s_name);
        break;
        
    } switchs_end;
}

void onPrintMessage(MaxExternalObject* maxObjectPtr)
{

}

/// This gets called when a list is sent to the object
/// @param maxObjectPtr object pointer
/// @param s message selector contains the text of a message and a pointer to the message object
/// @param argc number of atoms in the argv array
/// @param argv array of atoms holding the arguments.
void onList(MaxExternalObject* maxObjectPtr,
            t_symbol *s,
            short argc,
            t_atom *argv)
{
    post("%s\n", s->s_name);
    
    for (int i = 0; i < argc; i++)
    {
        t_atom* ap = &argv[i];
        switch (atom_gettype(ap))
        {
#ifdef MAXMSP
            case A_LONG:
                post("%ld: %ld", i + 1, atom_getlong(ap));
                break;                
#endif
            case A_FLOAT:
                post("%ld: %.2f", i + 1, atom_getfloat(ap));
                break;
            case A_SYM:
                post("%ld: %s",  i + 1, atom_getsym(ap)->s_name);
                break;
            default:
                post("%ld: unknown atom type (%ld)", i + 1, atom_gettype(ap));
                break;
        }
    }
}

/// @brief This is the function called by MaxMSP when the cursor is over an inlet or
/// outlet.
/// @param maxObjectPtr object pointer
/// @param box still don't know what this is
/// @param message either inlet  1 or outlet 2
/// @param arg inlet / outlet index
/// @param dstString pointer to destination: limited to 60 chars.
void inletAssistant(MaxExternalObject* maxObjectPtr,
                    void *box,
                    long message,
                    long arg,
                    char *destination)
{
    switch (message)
    {
        case 1: // inletMessage
            switch (arg)
            {
                case 0:
                    sprintf(destination, "A message list scan $1, stop, found, clear, connect $1");
                    break;
                default:
                    sprintf(destination, "some other inlet");
            }
            break;
        case 2:  // outletMessage
            switch (arg)
            {
                case 0:
                    sprintf(destination, "list: output of service characteristic and raw bytes");
                    break;
                case 1:
                    sprintf(destination, "list: out on notification recieved from subscribed device");
                    break;
                case 2:
                    sprintf(destination, "list: output on device connection status change");
                    break;
                case 3:
                    sprintf(destination, "list: output when new device found or on 'found' message");
                    break;
                case 4:
                    sprintf(destination, "list: output when new characteristic found");
                    break;
                default:
                    sprintf(destination, "some other outlet");
            }
            break;
    }
}


//------------------------------------------------------------------------------
#if defined(MAXMSP)
void coupleMethodsToExternal( t_class* c)
{
    class_addmethod(c, (method)onBang, "bang", 0);
    class_addmethod(c, (method)onPrintMessage, "print", 0);
    //    class_addmethod(c, (method)onList, "list", A_GIMME, 0);
    class_addmethod(c, (method)onAnyMessage, "anything", A_GIMME, 0);
    class_addmethod(c, (method)inletAssistant, "assist", A_CANT, 0);
}

int C74_EXPORT main(void)
{
    t_class* c = class_new("max-ble",
                           (method)myExternalConstructor,
                           (method)myExternDestructor,
                           (short)sizeof(MaxExternalObject),
                           0L,
                           0);
    coupleMethodsToExternal(c);
    class_register(CLASS_BOX, c);
    myExternClass = c;
    
    return 0;
}
#elif defined(PD)
void coupleMethodsToExternal(t_class *c)
{
    class_addbang(c, (t_method)onBang);
    class_addmethod(c, (t_method)onPrintMessage, gensym("print"), 0);
    class_addanything(c, (t_method)onAnyMessage);
}

__attribute__((visibility("default")))
void pd_ble_setup(void)
{
    t_class* c = class_new(
        gensym("pd_ble"),
        (t_newmethod)myExternalConstructor,
        (t_method)myExternDestructor,
        sizeof(MaxExternalObject),
        CLASS_DEFAULT,
        0
    );

    coupleMethodsToExternal(c);

    myExternClass = c;
}

#endif
