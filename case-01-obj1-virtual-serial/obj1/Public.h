/*++

Module Name:

    public.h

Abstract:

    This module contains the common declarations shared by driver
    and user applications.

Environment:

    user and kernel

--*/

//
// Define an Interface Guid so that apps can find the device and talk to it.
//

DEFINE_GUID (GUID_DEVINTERFACE_obj1,
    0xe9086f5b,0xd7ec,0x4f5e,0xaf,0xa1,0xb7,0x9c,0xae,0x1f,0xe0,0x61);
// {e9086f5b-d7ec-4f5e-afa1-b79cae1fe061}
