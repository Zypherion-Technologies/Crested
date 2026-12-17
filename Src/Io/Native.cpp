#include "Io/Native.h"
#include "Crt/Text/String.h"

#if defined( CRT_KERNEL_MODE )

extern "C" NTSYSAPI NTSTATUS
NTAPI
RtlFormatCurrentUserKeyPath(
    _Out_ PUNICODE_STRING CurrentUserKeyPath
    );

#define IO_REQUIRE_PASSIVE_LEVEL()                 \
    do                                             \
    {                                              \
        if ( KeGetCurrentIrql() != PASSIVE_LEVEL ) \
        {                                          \
            return Io::StatusInvalidDeviceState;   \
        }                                          \
    } while ( 0 )

#else

#include "Pe/Exports.h"
#include "Std/Threading/Atomic.h"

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

static constexpr PCSTR NativeRoutineNames[] = {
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

static Std::Atomic< PVOID > NativeRoutineAddresses[ static_cast< SIZE_T >(
    NativeRoutine::Count
    ) ];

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

template< typename RoutineType >
[[nodiscard]]
static RoutineType
GetRoutine(
    _In_ NativeRoutine Routine
    ) noexcept
{
    const SIZE_T Index   = static_cast< SIZE_T >( Routine );
    PVOID        Address = NativeRoutineAddresses[ Index ].Load( Std::MemoryOrder::Acquire );

    if ( Address == nullptr )
    {
        Address = Pe::ResolveProcedure( L"ntdll.dll", NativeRoutineNames[ Index ] );
        NativeRoutineAddresses[ Index ].Store( Address, Std::MemoryOrder::Release );
    }

    return reinterpret_cast< RoutineType >( Address );
}

#endif

static constexpr SIZE_T MaximumNameBytes = 0xFFFE;

NTSTATUS
Io::Native::InitializeName(
    _Out_ UNICODE_STRING& Name,
    _In_opt_z_ PCWSTR Text
    ) noexcept
{
    Name.Length        = 0;
    Name.MaximumLength = 0;
    Name.Buffer        = nullptr;

    if ( Text == nullptr )
    {
        return Io::StatusSuccess;
    }

    const SIZE_T Length = wcslen( Text );

    if ( Length > ( MaximumNameBytes / sizeof( WCHAR ) ) - 1 )
    {
        return Io::StatusNameTooLong;
    }

    Name.Length        = static_cast< USHORT >( Length * sizeof( WCHAR ) );
    Name.MaximumLength = static_cast< USHORT >( Name.Length + sizeof( WCHAR ) );
    Name.Buffer        = const_cast< PWSTR >( Text );

    return Io::StatusSuccess;
}

VOID
Io::Native::InitializeAttributes(
    _Out_ OBJECT_ATTRIBUTES& Attributes,
    _In_ UNICODE_STRING& Name,
    _In_opt_ HANDLE RootDirectory
    ) noexcept
{
    Attributes.Length                   = sizeof( OBJECT_ATTRIBUTES );
    Attributes.RootDirectory            = RootDirectory;
    Attributes.ObjectName               = &Name;
    Attributes.SecurityDescriptor       = nullptr;
    Attributes.SecurityQualityOfService = nullptr;
#if defined( CRT_KERNEL_MODE )
    Attributes.Attributes = Io::Native::AttributeCaseInsensitive | Io::Native::AttributeKernelHandle;
#else
    Attributes.Attributes = Io::Native::AttributeCaseInsensitive;
#endif
}

NTSTATUS
Io::Native::CreateOrOpenFile(
    _Out_ PHANDLE FileHandle,
    _In_ ACCESS_MASK DesiredAccess,
    _In_ OBJECT_ATTRIBUTES& Attributes,
    _Out_ IO_STATUS_BLOCK& IoStatus,
    _In_ ULONG FileAttributes,
    _In_ ULONG ShareAccess,
    _In_ ULONG CreateDisposition,
    _In_ ULONG CreateOptions
    ) noexcept
{
    *FileHandle = nullptr;

#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwCreateFile(
        FileHandle,
        DesiredAccess,
        &Attributes,
        &IoStatus,
        nullptr,
        FileAttributes,
        ShareAccess,
        CreateDisposition,
        CreateOptions,
        nullptr,
        0
    );
#else
    const CreateFileRoutine Routine = GetRoutine< CreateFileRoutine >( NativeRoutine::NtCreateFile );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine(
        FileHandle,
        DesiredAccess,
        &Attributes,
        &IoStatus,
        nullptr,
        FileAttributes,
        ShareAccess,
        CreateDisposition,
        CreateOptions,
        nullptr,
        0
    );
#endif
}

NTSTATUS
Io::Native::ReadFile(
    _In_ HANDLE FileHandle,
    _Out_ IO_STATUS_BLOCK& IoStatus,
    _Out_writes_bytes_( Length ) PVOID Buffer,
    _In_ ULONG Length,
    _In_opt_ PLARGE_INTEGER ByteOffset
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwReadFile( FileHandle, nullptr, nullptr, nullptr, &IoStatus, Buffer, Length, ByteOffset, nullptr );
#else
    const TransferRoutine Routine = GetRoutine< TransferRoutine >( NativeRoutine::NtReadFile );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine( FileHandle, nullptr, nullptr, nullptr, &IoStatus, Buffer, Length, ByteOffset, nullptr );
#endif
}

NTSTATUS
Io::Native::WriteFile(
    _In_ HANDLE FileHandle,
    _Out_ IO_STATUS_BLOCK& IoStatus,
    _In_reads_bytes_( Length ) const VOID* Buffer,
    _In_ ULONG Length,
    _In_opt_ PLARGE_INTEGER ByteOffset
    ) noexcept
{
    const PVOID Data = const_cast< PVOID >( Buffer );

#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwWriteFile( FileHandle, nullptr, nullptr, nullptr, &IoStatus, Data, Length, ByteOffset, nullptr );
#else
    const TransferRoutine Routine = GetRoutine< TransferRoutine >( NativeRoutine::NtWriteFile );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine( FileHandle, nullptr, nullptr, nullptr, &IoStatus, Data, Length, ByteOffset, nullptr );
#endif
}

NTSTATUS
Io::Native::QueryInformationFile(
    _In_ HANDLE FileHandle,
    _Out_ IO_STATUS_BLOCK& IoStatus,
    _Out_writes_bytes_( Length ) PVOID Information,
    _In_ ULONG Length,
    _In_ ULONG InformationClass
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwQueryInformationFile(
        FileHandle,
        &IoStatus,
        Information,
        Length,
        static_cast< FILE_INFORMATION_CLASS >( InformationClass )
    );
#else
    const FileInformationRoutine Routine =
        GetRoutine< FileInformationRoutine >( NativeRoutine::NtQueryInformationFile );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine( FileHandle, &IoStatus, Information, Length, InformationClass );
#endif
}

NTSTATUS
Io::Native::SetInformationFile(
    _In_ HANDLE FileHandle,
    _Out_ IO_STATUS_BLOCK& IoStatus,
    _In_reads_bytes_( Length ) PVOID Information,
    _In_ ULONG Length,
    _In_ ULONG InformationClass
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwSetInformationFile(
        FileHandle,
        &IoStatus,
        Information,
        Length,
        static_cast< FILE_INFORMATION_CLASS >( InformationClass )
    );
#else
    const FileInformationRoutine Routine = GetRoutine< FileInformationRoutine >( NativeRoutine::NtSetInformationFile );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine( FileHandle, &IoStatus, Information, Length, InformationClass );
#endif
}

NTSTATUS
Io::Native::FlushBuffersFile(
    _In_ HANDLE FileHandle,
    _Out_ IO_STATUS_BLOCK& IoStatus
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwFlushBuffersFile( FileHandle, &IoStatus );
#else
    const FlushFileRoutine Routine = GetRoutine< FlushFileRoutine >( NativeRoutine::NtFlushBuffersFile );

    return Routine != nullptr ? Routine( FileHandle, &IoStatus ) : Io::StatusProcedureNotFound;
#endif
}

NTSTATUS
Io::Native::QueryDirectoryFile(
    _In_ HANDLE FileHandle,
    _Out_ IO_STATUS_BLOCK& IoStatus,
    _Out_writes_bytes_( Length ) PVOID Information,
    _In_ ULONG Length,
    _In_ ULONG InformationClass,
    _In_ BOOLEAN RestartScan
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwQueryDirectoryFile(
        FileHandle,
        nullptr,
        nullptr,
        nullptr,
        &IoStatus,
        Information,
        Length,
        static_cast< FILE_INFORMATION_CLASS >( InformationClass ),
        FALSE,
        nullptr,
        RestartScan
    );
#else
    const QueryDirectoryRoutine Routine = GetRoutine< QueryDirectoryRoutine >( NativeRoutine::NtQueryDirectoryFile );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine(
        FileHandle,
        nullptr,
        nullptr,
        nullptr,
        &IoStatus,
        Information,
        Length,
        InformationClass,
        FALSE,
        nullptr,
        RestartScan
    );
#endif
}

NTSTATUS
Io::Native::Close(
    _In_ HANDLE Handle
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwClose( Handle );
#else
    const HandleRoutine Routine = GetRoutine< HandleRoutine >( NativeRoutine::NtClose );

    return Routine != nullptr ? Routine( Handle ) : Io::StatusProcedureNotFound;
#endif
}

NTSTATUS
Io::Native::CreateKey(
    _Out_ PHANDLE KeyHandle,
    _In_ ACCESS_MASK DesiredAccess,
    _In_ OBJECT_ATTRIBUTES& Attributes,
    _In_ ULONG CreateOptions,
    _Out_opt_ PULONG Disposition
    ) noexcept
{
    *KeyHandle = nullptr;

#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwCreateKey( KeyHandle, DesiredAccess, &Attributes, 0, nullptr, CreateOptions, Disposition );
#else
    const CreateKeyRoutine Routine = GetRoutine< CreateKeyRoutine >( NativeRoutine::NtCreateKey );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine( KeyHandle, DesiredAccess, &Attributes, 0, nullptr, CreateOptions, Disposition );
#endif
}

NTSTATUS
Io::Native::OpenKey(
    _Out_ PHANDLE KeyHandle,
    _In_ ACCESS_MASK DesiredAccess,
    _In_ OBJECT_ATTRIBUTES& Attributes
    ) noexcept
{
    *KeyHandle = nullptr;

#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwOpenKey( KeyHandle, DesiredAccess, &Attributes );
#else
    const OpenKeyRoutine Routine = GetRoutine< OpenKeyRoutine >( NativeRoutine::NtOpenKey );

    return Routine != nullptr ? Routine( KeyHandle, DesiredAccess, &Attributes ) : Io::StatusProcedureNotFound;
#endif
}

NTSTATUS
Io::Native::SetValueKey(
    _In_ HANDLE KeyHandle,
    _In_ UNICODE_STRING& ValueName,
    _In_ ULONG Type,
    _In_reads_bytes_opt_( DataSize ) const VOID* Data,
    _In_ ULONG DataSize
    ) noexcept
{
    const PVOID Buffer = const_cast< PVOID >( Data );

#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwSetValueKey( KeyHandle, &ValueName, 0, Type, Buffer, DataSize );
#else
    const SetValueRoutine Routine = GetRoutine< SetValueRoutine >( NativeRoutine::NtSetValueKey );

    return Routine != nullptr ? Routine( KeyHandle, &ValueName, 0, Type, Buffer, DataSize )
                              : Io::StatusProcedureNotFound;
#endif
}

NTSTATUS
Io::Native::QueryValueKey(
    _In_ HANDLE KeyHandle,
    _In_ UNICODE_STRING& ValueName,
    _In_ ULONG InformationClass,
    _Out_writes_bytes_opt_( Length ) PVOID Information,
    _In_ ULONG Length,
    _Out_ PULONG ResultLength
    ) noexcept
{
    *ResultLength = 0;

#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwQueryValueKey(
        KeyHandle,
        &ValueName,
        static_cast< KEY_VALUE_INFORMATION_CLASS >( InformationClass ),
        Information,
        Length,
        ResultLength
    );
#else
    const QueryValueRoutine Routine = GetRoutine< QueryValueRoutine >( NativeRoutine::NtQueryValueKey );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine( KeyHandle, &ValueName, InformationClass, Information, Length, ResultLength );
#endif
}

NTSTATUS
Io::Native::DeleteKey(
    _In_ HANDLE KeyHandle
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwDeleteKey( KeyHandle );
#else
    const HandleRoutine Routine = GetRoutine< HandleRoutine >( NativeRoutine::NtDeleteKey );

    return Routine != nullptr ? Routine( KeyHandle ) : Io::StatusProcedureNotFound;
#endif
}

NTSTATUS
Io::Native::DeleteValueKey(
    _In_ HANDLE KeyHandle,
    _In_ UNICODE_STRING& ValueName
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwDeleteValueKey( KeyHandle, &ValueName );
#else
    const DeleteValueRoutine Routine = GetRoutine< DeleteValueRoutine >( NativeRoutine::NtDeleteValueKey );

    return Routine != nullptr ? Routine( KeyHandle, &ValueName ) : Io::StatusProcedureNotFound;
#endif
}

NTSTATUS
Io::Native::EnumerateKey(
    _In_ HANDLE KeyHandle,
    _In_ ULONG Index,
    _In_ ULONG InformationClass,
    _Out_writes_bytes_opt_( Length ) PVOID Information,
    _In_ ULONG Length,
    _Out_ PULONG ResultLength
    ) noexcept
{
    *ResultLength = 0;

#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwEnumerateKey(
        KeyHandle,
        Index,
        static_cast< KEY_INFORMATION_CLASS >( InformationClass ),
        Information,
        Length,
        ResultLength
    );
#else
    const EnumerateRoutine Routine = GetRoutine< EnumerateRoutine >( NativeRoutine::NtEnumerateKey );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine( KeyHandle, Index, InformationClass, Information, Length, ResultLength );
#endif
}

NTSTATUS
Io::Native::EnumerateValueKey(
    _In_ HANDLE KeyHandle,
    _In_ ULONG Index,
    _In_ ULONG InformationClass,
    _Out_writes_bytes_opt_( Length ) PVOID Information,
    _In_ ULONG Length,
    _Out_ PULONG ResultLength
    ) noexcept
{
    *ResultLength = 0;

#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwEnumerateValueKey(
        KeyHandle,
        Index,
        static_cast< KEY_VALUE_INFORMATION_CLASS >( InformationClass ),
        Information,
        Length,
        ResultLength
    );
#else
    const EnumerateRoutine Routine = GetRoutine< EnumerateRoutine >( NativeRoutine::NtEnumerateValueKey );

    if ( Routine == nullptr )
    {
        return Io::StatusProcedureNotFound;
    }

    return Routine( KeyHandle, Index, InformationClass, Information, Length, ResultLength );
#endif
}

NTSTATUS
Io::Native::FlushKey(
    _In_ HANDLE KeyHandle
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return ZwFlushKey( KeyHandle );
#else
    const HandleRoutine Routine = GetRoutine< HandleRoutine >( NativeRoutine::NtFlushKey );

    return Routine != nullptr ? Routine( KeyHandle ) : Io::StatusProcedureNotFound;
#endif
}

NTSTATUS
Io::Native::FormatCurrentUserKeyPath(
    _Out_ UNICODE_STRING& Path
    ) noexcept
{
    Path.Length        = 0;
    Path.MaximumLength = 0;
    Path.Buffer        = nullptr;

#if defined( CRT_KERNEL_MODE )
    IO_REQUIRE_PASSIVE_LEVEL();

    return RtlFormatCurrentUserKeyPath( &Path );
#else
    const FormatPathRoutine Routine = GetRoutine< FormatPathRoutine >( NativeRoutine::RtlFormatCurrentUserKeyPath );

    return Routine != nullptr ? Routine( &Path ) : Io::StatusProcedureNotFound;
#endif
}

VOID
Io::Native::FreeUnicodeString(
    _Inout_ UNICODE_STRING& Text
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    RtlFreeUnicodeString( &Text );
#else
    const FreeStringRoutine Routine = GetRoutine< FreeStringRoutine >( NativeRoutine::RtlFreeUnicodeString );

    if ( Routine != nullptr )
    {
        Routine( &Text );
    }
#endif
}
