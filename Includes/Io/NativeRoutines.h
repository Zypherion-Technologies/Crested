#pragma once

#include "Io/Native.h"

namespace Io::Native
{
    inline constexpr SIZE_T MaximumNameBytes = 0xFFFE;
}

#if defined( CRT_KERNEL_MODE )

extern "C" NTSYSAPI NTSTATUS
NTAPI
RtlFormatCurrentUserKeyPath(
    _Out_ PUNICODE_STRING CurrentUserKeyPath
    );

#else

namespace Io::Native
{
    enum class NativeRoutine : ULONG
    {
        NtCreateFile,
        NtReadFile,
        NtWriteFile,
        NtQueryInformationFile,
        NtSetInformationFile,
        NtFlushBuffersFile,
        NtQueryDirectoryFile,
        NtClose,
        NtCreateKey,
        NtOpenKey,
        NtSetValueKey,
        NtQueryValueKey,
        NtDeleteKey,
        NtDeleteValueKey,
        NtEnumerateKey,
        NtEnumerateValueKey,
        NtFlushKey,
        RtlFormatCurrentUserKeyPath,
        RtlFreeUnicodeString,
        Count
    };

    inline constexpr PCSTR NativeRoutineNames[] = {
        "NtCreateFile",
        "NtReadFile",
        "NtWriteFile",
        "NtQueryInformationFile",
        "NtSetInformationFile",
        "NtFlushBuffersFile",
        "NtQueryDirectoryFile",
        "NtClose",
        "NtCreateKey",
        "NtOpenKey",
        "NtSetValueKey",
        "NtQueryValueKey",
        "NtDeleteKey",
        "NtDeleteValueKey",
        "NtEnumerateKey",
        "NtEnumerateValueKey",
        "NtFlushKey",
        "RtlFormatCurrentUserKeyPath",
        "RtlFreeUnicodeString",
    };

    static_assert( ARRAYSIZE( NativeRoutineNames ) == static_cast< SIZE_T >( NativeRoutine::Count ) );

    using CreateFileRoutine = NTSTATUS( NTAPI* )(
        PHANDLE,
        ACCESS_MASK,
        POBJECT_ATTRIBUTES,
        PIO_STATUS_BLOCK,
        PLARGE_INTEGER,
        ULONG,
        ULONG,
        ULONG,
        ULONG,
        PVOID,
        ULONG
    );
    using TransferRoutine =
        NTSTATUS( NTAPI* )( HANDLE, HANDLE, PVOID, PVOID, PIO_STATUS_BLOCK, PVOID, ULONG, PLARGE_INTEGER, PULONG );
    using FileInformationRoutine = NTSTATUS( NTAPI* )( HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG, ULONG );
    using FlushFileRoutine       = NTSTATUS( NTAPI* )( HANDLE, PIO_STATUS_BLOCK );
    using QueryDirectoryRoutine  = NTSTATUS( NTAPI* )(
        HANDLE,
        HANDLE,
        PVOID,
        PVOID,
        PIO_STATUS_BLOCK,
        PVOID,
        ULONG,
        ULONG,
        BOOLEAN,
        PUNICODE_STRING,
        BOOLEAN
    );
    using HandleRoutine = NTSTATUS( NTAPI* )( HANDLE );
    using CreateKeyRoutine =
        NTSTATUS( NTAPI* )( PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, ULONG, PUNICODE_STRING, ULONG, PULONG );
    using OpenKeyRoutine     = NTSTATUS( NTAPI* )( PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES );
    using SetValueRoutine    = NTSTATUS( NTAPI* )( HANDLE, PUNICODE_STRING, ULONG, ULONG, PVOID, ULONG );
    using QueryValueRoutine  = NTSTATUS( NTAPI* )( HANDLE, PUNICODE_STRING, ULONG, PVOID, ULONG, PULONG );
    using DeleteValueRoutine = NTSTATUS( NTAPI* )( HANDLE, PUNICODE_STRING );
    using EnumerateRoutine   = NTSTATUS( NTAPI* )( HANDLE, ULONG, ULONG, PVOID, ULONG, PULONG );
    using FormatPathRoutine  = NTSTATUS( NTAPI* )( PUNICODE_STRING );
    using FreeStringRoutine  = VOID( NTAPI* )( PUNICODE_STRING );

    [[nodiscard]]
    PVOID
    ResolveRoutine(
        _In_ NativeRoutine Routine
        ) noexcept;

    template< typename RoutineType >
    [[nodiscard]]
    RoutineType
    GetRoutine(
        _In_ NativeRoutine Routine
        ) noexcept
    {
        return reinterpret_cast< RoutineType >( ResolveRoutine( Routine ) );
    }
}

#endif
