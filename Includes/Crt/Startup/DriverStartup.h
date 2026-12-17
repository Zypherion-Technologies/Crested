#pragma once

#include "Crt/Core/Platform.h"

#if defined( CRT_KERNEL_MODE )

extern "C"
{
    NTSTATUS
    DriverEntry(
        _In_ PDRIVER_OBJECT DriverObject,
        _In_ PUNICODE_STRING RegistryPath
        );

    NTSTATUS
    CrtDriverEntry(
        _In_ PDRIVER_OBJECT DriverObject,
        _In_ PUNICODE_STRING RegistryPath
        );
}

#endif
