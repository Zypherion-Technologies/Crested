#pragma once

#include "Crt/Core/Platform.h"

#if !defined( CRT_KERNEL_MODE )
#include <winternl.h>
#endif

namespace Io
{
    inline constexpr NTSTATUS StatusSuccess             = 0;
    inline constexpr NTSTATUS StatusBufferOverflow      = static_cast< NTSTATUS >( 0x80000005UL );
    inline constexpr NTSTATUS StatusNoMoreFiles         = static_cast< NTSTATUS >( 0x80000006UL );
    inline constexpr NTSTATUS StatusNoMoreEntries       = static_cast< NTSTATUS >( 0x8000001AUL );
    inline constexpr NTSTATUS StatusInvalidHandle       = static_cast< NTSTATUS >( 0xC0000008UL );
    inline constexpr NTSTATUS StatusInvalidDeviceState  = static_cast< NTSTATUS >( 0xC0000184UL );
    inline constexpr NTSTATUS StatusInvalidParameter    = static_cast< NTSTATUS >( 0xC000000DUL );
    inline constexpr NTSTATUS StatusNoSuchFile          = static_cast< NTSTATUS >( 0xC000000FUL );
    inline constexpr NTSTATUS StatusEndOfFile           = static_cast< NTSTATUS >( 0xC0000011UL );
    inline constexpr NTSTATUS StatusNoMemory            = static_cast< NTSTATUS >( 0xC0000017UL );
    inline constexpr NTSTATUS StatusBufferTooSmall      = static_cast< NTSTATUS >( 0xC0000023UL );
    inline constexpr NTSTATUS StatusObjectTypeMismatch  = static_cast< NTSTATUS >( 0xC0000024UL );
    inline constexpr NTSTATUS StatusObjectNameInvalid   = static_cast< NTSTATUS >( 0xC0000033UL );
    inline constexpr NTSTATUS StatusObjectNameNotFound  = static_cast< NTSTATUS >( 0xC0000034UL );
    inline constexpr NTSTATUS StatusObjectNameCollision = static_cast< NTSTATUS >( 0xC0000035UL );
    inline constexpr NTSTATUS StatusObjectPathNotFound  = static_cast< NTSTATUS >( 0xC000003AUL );
    inline constexpr NTSTATUS StatusProcedureNotFound   = static_cast< NTSTATUS >( 0xC000007AUL );
    inline constexpr NTSTATUS StatusIntegerOverflow     = static_cast< NTSTATUS >( 0xC0000095UL );
    inline constexpr NTSTATUS StatusDirectoryNotEmpty   = static_cast< NTSTATUS >( 0xC0000101UL );
    inline constexpr NTSTATUS StatusNameTooLong         = static_cast< NTSTATUS >( 0xC0000106UL );
    inline constexpr NTSTATUS StatusCannotDelete        = static_cast< NTSTATUS >( 0xC0000121UL );

    [[nodiscard]]
    constexpr BOOLEAN
    Succeeded(
        _In_ NTSTATUS Status
        ) noexcept
    {
        return Status >= 0 ? TRUE : FALSE;
    }
}

namespace Io::Native
{
    inline constexpr ULONG AttributeCaseInsensitive = 0x00000040;
    inline constexpr ULONG AttributeKernelHandle    = 0x00000200;

    inline constexpr ULONG DispositionOpen        = 1;
    inline constexpr ULONG DispositionCreate      = 2;
    inline constexpr ULONG DispositionOpenIf      = 3;
    inline constexpr ULONG DispositionOverwrite   = 4;
    inline constexpr ULONG DispositionOverwriteIf = 5;

    inline constexpr ULONG OptionDirectoryFile         = 0x00000001;
    inline constexpr ULONG OptionSynchronousIoNonAlert = 0x00000020;
    inline constexpr ULONG OptionNonDirectoryFile      = 0x00000040;

    inline constexpr ULONG_PTR ResultOpened  = 1;
    inline constexpr ULONG_PTR ResultCreated = 2;

    inline constexpr ULONG FileDirectoryInformationClass   = 1;
    inline constexpr ULONG FileBasicInformationClass       = 4;
    inline constexpr ULONG FileStandardInformationClass    = 5;
    inline constexpr ULONG FileDispositionInformationClass = 13;
    inline constexpr ULONG FilePositionInformationClass    = 14;
    inline constexpr ULONG FileEndOfFileInformationClass   = 20;

    inline constexpr ULONG KeyBasicInformationClass        = 0;
    inline constexpr ULONG KeyValueBasicInformationClass   = 0;
    inline constexpr ULONG KeyValuePartialInformationClass = 2;

    inline constexpr ULONG KeyCreatedNew = 1;

    struct FileBasicInformation
    {
        LARGE_INTEGER CreationTime;
        LARGE_INTEGER LastAccessTime;
        LARGE_INTEGER LastWriteTime;
        LARGE_INTEGER ChangeTime;
        ULONG         FileAttributes;
    };

    struct FileStandardInformation
    {
        LARGE_INTEGER AllocationSize;
        LARGE_INTEGER EndOfFile;
        ULONG         NumberOfLinks;
        BOOLEAN       DeletePending;
        BOOLEAN       Directory;
    };

    struct FilePositionInformation
    {
        LARGE_INTEGER CurrentByteOffset;
    };

    struct FileEndOfFileInformation
    {
        LARGE_INTEGER EndOfFile;
    };

    struct FileDispositionInformation
    {
        BOOLEAN Delete;
    };

    struct FileDirectoryInformation
    {
        ULONG         NextEntryOffset;
        ULONG         FileIndex;
        LARGE_INTEGER CreationTime;
        LARGE_INTEGER LastAccessTime;
        LARGE_INTEGER LastWriteTime;
        LARGE_INTEGER ChangeTime;
        LARGE_INTEGER EndOfFile;
        LARGE_INTEGER AllocationSize;
        ULONG         FileAttributes;
        ULONG         FileNameLength;
        WCHAR         FileName[ 1 ];
    };

    struct KeyBasicInformation
    {
        LARGE_INTEGER LastWriteTime;
        ULONG         TitleIndex;
        ULONG         NameLength;
        WCHAR         Name[ 1 ];
    };

    struct KeyValueBasicInformation
    {
        ULONG TitleIndex;
        ULONG Type;
        ULONG NameLength;
        WCHAR Name[ 1 ];
    };

    struct KeyValuePartialInformation
    {
        ULONG TitleIndex;
        ULONG Type;
        ULONG DataLength;
        UCHAR Data[ 1 ];
    };

#if defined( CRT_KERNEL_MODE )
    static_assert( sizeof( FileBasicInformation ) == sizeof( FILE_BASIC_INFORMATION ) );
    static_assert( sizeof( FileStandardInformation ) == sizeof( FILE_STANDARD_INFORMATION ) );
    static_assert( sizeof( FilePositionInformation ) == sizeof( FILE_POSITION_INFORMATION ) );
    static_assert( sizeof( FileEndOfFileInformation ) == sizeof( FILE_END_OF_FILE_INFORMATION ) );
    static_assert( sizeof( FileDispositionInformation ) == sizeof( FILE_DISPOSITION_INFORMATION ) );
    static_assert( sizeof( FileDirectoryInformation ) == sizeof( FILE_DIRECTORY_INFORMATION ) );
    static_assert( sizeof( KeyBasicInformation ) == sizeof( KEY_BASIC_INFORMATION ) );
    static_assert( sizeof( KeyValueBasicInformation ) == sizeof( KEY_VALUE_BASIC_INFORMATION ) );
    static_assert( sizeof( KeyValuePartialInformation ) == sizeof( KEY_VALUE_PARTIAL_INFORMATION ) );
    static_assert( FileDirectoryInformationClass == ::FileDirectoryInformation );
    static_assert( FileStandardInformationClass == ::FileStandardInformation );
    static_assert( FileEndOfFileInformationClass == ::FileEndOfFileInformation );
    static_assert( KeyValuePartialInformationClass == ::KeyValuePartialInformation );
#endif

    [[nodiscard]]
    NTSTATUS
    InitializeName(
        _Out_ UNICODE_STRING& Name,
        _In_opt_z_ PCWSTR Text
        ) noexcept;

    VOID
    InitializeAttributes(
        _Out_ OBJECT_ATTRIBUTES& Attributes,
        _In_ UNICODE_STRING& Name,
        _In_opt_ HANDLE RootDirectory
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    CreateOrOpenFile(
        _Out_ PHANDLE FileHandle,
        _In_ ACCESS_MASK DesiredAccess,
        _In_ OBJECT_ATTRIBUTES& Attributes,
        _Out_ IO_STATUS_BLOCK& IoStatus,
        _In_ ULONG FileAttributes,
        _In_ ULONG ShareAccess,
        _In_ ULONG CreateDisposition,
        _In_ ULONG CreateOptions
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    ReadFile(
        _In_ HANDLE FileHandle,
        _Out_ IO_STATUS_BLOCK& IoStatus,
        _Out_writes_bytes_( Length ) PVOID Buffer,
        _In_ ULONG Length,
        _In_opt_ PLARGE_INTEGER ByteOffset
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    WriteFile(
        _In_ HANDLE FileHandle,
        _Out_ IO_STATUS_BLOCK& IoStatus,
        _In_reads_bytes_( Length ) const VOID* Buffer,
        _In_ ULONG Length,
        _In_opt_ PLARGE_INTEGER ByteOffset
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    QueryInformationFile(
        _In_ HANDLE FileHandle,
        _Out_ IO_STATUS_BLOCK& IoStatus,
        _Out_writes_bytes_( Length ) PVOID Information,
        _In_ ULONG Length,
        _In_ ULONG InformationClass
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    SetInformationFile(
        _In_ HANDLE FileHandle,
        _Out_ IO_STATUS_BLOCK& IoStatus,
        _In_reads_bytes_( Length ) PVOID Information,
        _In_ ULONG Length,
        _In_ ULONG InformationClass
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    FlushBuffersFile(
        _In_ HANDLE FileHandle,
        _Out_ IO_STATUS_BLOCK& IoStatus
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    QueryDirectoryFile(
        _In_ HANDLE FileHandle,
        _Out_ IO_STATUS_BLOCK& IoStatus,
        _Out_writes_bytes_( Length ) PVOID Information,
        _In_ ULONG Length,
        _In_ ULONG InformationClass,
        _In_ BOOLEAN RestartScan
        ) noexcept;

    NTSTATUS
    Close(
        _In_ HANDLE Handle
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    CreateKey(
        _Out_ PHANDLE KeyHandle,
        _In_ ACCESS_MASK DesiredAccess,
        _In_ OBJECT_ATTRIBUTES& Attributes,
        _In_ ULONG CreateOptions,
        _Out_opt_ PULONG Disposition
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    OpenKey(
        _Out_ PHANDLE KeyHandle,
        _In_ ACCESS_MASK DesiredAccess,
        _In_ OBJECT_ATTRIBUTES& Attributes
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    SetValueKey(
        _In_ HANDLE KeyHandle,
        _In_ UNICODE_STRING& ValueName,
        _In_ ULONG Type,
        _In_reads_bytes_opt_( DataSize ) const VOID* Data,
        _In_ ULONG DataSize
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    QueryValueKey(
        _In_ HANDLE KeyHandle,
        _In_ UNICODE_STRING& ValueName,
        _In_ ULONG InformationClass,
        _Out_writes_bytes_opt_( Length ) PVOID Information,
        _In_ ULONG Length,
        _Out_ PULONG ResultLength
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    DeleteKey(
        _In_ HANDLE KeyHandle
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    DeleteValueKey(
        _In_ HANDLE KeyHandle,
        _In_ UNICODE_STRING& ValueName
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    EnumerateKey(
        _In_ HANDLE KeyHandle,
        _In_ ULONG Index,
        _In_ ULONG InformationClass,
        _Out_writes_bytes_opt_( Length ) PVOID Information,
        _In_ ULONG Length,
        _Out_ PULONG ResultLength
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    EnumerateValueKey(
        _In_ HANDLE KeyHandle,
        _In_ ULONG Index,
        _In_ ULONG InformationClass,
        _Out_writes_bytes_opt_( Length ) PVOID Information,
        _In_ ULONG Length,
        _Out_ PULONG ResultLength
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    FlushKey(
        _In_ HANDLE KeyHandle
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    FormatCurrentUserKeyPath(
        _Out_ UNICODE_STRING& Path
        ) noexcept;

    VOID
    FreeUnicodeString(
        _Inout_ UNICODE_STRING& Text
        ) noexcept;
}
