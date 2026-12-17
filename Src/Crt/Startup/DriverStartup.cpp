#include "Crt/Startup/DriverStartup.h"
#include "Crt/Security/LoadConfig.h"
#include "Crt/Security/SecurityCookie.h"
#include "Crt/Startup/Initializers.h"

static PDRIVER_UNLOAD DriverUnloadRoutine;

static VOID
CrtDriverUnload(
    _In_ PDRIVER_OBJECT DriverObject
    )
{
    if ( DriverUnloadRoutine != nullptr )
    {
        DriverUnloadRoutine( DriverObject );
    }

    Crt::RunTerminators();
}

CRT_NO_STACK_PROTECTOR
NTSTATUS
CrtDriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath
    )
{
    __security_init_cookie();

    if ( Crt::RunInitializers() == FALSE )
    {
        Crt::RunTerminators();
        return STATUS_FAILED_DRIVER_ENTRY;
    }

    const NTSTATUS Status = DriverEntry( DriverObject, RegistryPath );

    if ( !NT_SUCCESS( Status ) )
    {
        Crt::RunTerminators();
        return Status;
    }

    if ( DriverObject != nullptr && DriverObject->DriverUnload != nullptr )
    {
        DriverUnloadRoutine        = DriverObject->DriverUnload;
        DriverObject->DriverUnload = CrtDriverUnload;
    }

    return Status;
}
