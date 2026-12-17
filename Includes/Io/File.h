#pragma once

#include "Io/Native.h"
#include "Std/Containers/Vector.h"
#include "Std/Text/String.h"

namespace Io
{
    enum class FileAccess : ULONG
    {
        Read,
        Write,
        ReadWrite
    };

    enum class FileMode : ULONG
    {
        OpenExisting,
        CreateNew,
        CreateAlways,
        OpenAlways,
        TruncateExisting
    };

    struct FileInformation
    {
        ULONG64 Size;
        ULONG64 AllocationSize;
        LONG64  CreationTime;
        LONG64  LastWriteTime;
        ULONG   Attributes;
        BOOLEAN Directory;
    };

    struct DirectoryEntry
    {
        PCWSTR  Name;
        ULONG   NameLength;
        ULONG64 Size;
        LONG64  LastWriteTime;
        ULONG   Attributes;
        BOOLEAN Directory;
    };

    using DirectoryCallback = BOOLEAN ( * )( _In_ const DirectoryEntry& Entry, _In_opt_ PVOID Context );

    class File
    {
    public:
        constexpr File(
            VOID
            ) noexcept :
            Handle( nullptr )
        {
        }

        File(
            _Inout_ File&& Other
            ) noexcept;

        File&
        operator=(
            _Inout_ File&& Other
            ) noexcept;

        File(
            _In_ const File& Other
            ) = delete;

        File&
        operator=(
            _In_ const File& Other
            ) = delete;

        ~File(
            VOID
            );

        [[nodiscard]]
        NTSTATUS
        Open(
            _In_z_ PCWSTR Path,
            _In_ FileAccess Access,
            _In_ FileMode Mode
            ) noexcept;

        VOID
        Close(
            VOID
            ) noexcept;

        [[nodiscard]]
        BOOLEAN
        IsOpen(
            VOID
            ) const noexcept;

        [[nodiscard]]
        HANDLE
        NativeHandle(
            VOID
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        Read(
            _Out_writes_bytes_to_( Size, *BytesRead ) PVOID Buffer,
            _In_ ULONG Size,
            _Out_ PULONG BytesRead
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        ReadAt(
            _In_ ULONG64 Offset,
            _Out_writes_bytes_to_( Size, *BytesRead ) PVOID Buffer,
            _In_ ULONG Size,
            _Out_ PULONG BytesRead
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        Write(
            _In_reads_bytes_( Size ) const VOID* Buffer,
            _In_ ULONG Size,
            _Out_opt_ PULONG BytesWritten
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        WriteAt(
            _In_ ULONG64 Offset,
            _In_reads_bytes_( Size ) const VOID* Buffer,
            _In_ ULONG Size,
            _Out_opt_ PULONG BytesWritten
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        GetSize(
            _Out_ ULONG64* Size
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        SetSize(
            _In_ ULONG64 Size
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        GetPosition(
            _Out_ ULONG64* Position
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        SetPosition(
            _In_ ULONG64 Position
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        GetInformation(
            _Out_ FileInformation* Information
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        Flush(
            VOID
            ) noexcept;

    private:
        [[nodiscard]]
        NTSTATUS
        Transfer(
            _In_ BOOLEAN Writing,
            _In_opt_ PLARGE_INTEGER Offset,
            _Inout_updates_bytes_( Size ) PVOID Buffer,
            _In_ ULONG Size,
            _Out_opt_ PULONG Transferred
            ) noexcept;

        HANDLE Handle;
    };

    [[nodiscard]]
    NTSTATUS
    QueryFileInformation(
        _In_z_ PCWSTR Path,
        _Out_ FileInformation* Information
        ) noexcept;

    [[nodiscard]]
    BOOLEAN
    PathExists(
        _In_z_ PCWSTR Path
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    RemoveFile(
        _In_z_ PCWSTR Path
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    MakeDirectory(
        _In_z_ PCWSTR Path,
        _Out_opt_ PBOOLEAN Created
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    RemoveEmptyDirectory(
        _In_z_ PCWSTR Path
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    EnumerateDirectory(
        _In_z_ PCWSTR Path,
        _In_ DirectoryCallback Callback,
        _In_opt_ PVOID Context
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    ReadWholeFile(
        _In_z_ PCWSTR Path,
        _Out_ Std::Vector< UCHAR >& Contents
        ) noexcept;

    [[nodiscard]]
    NTSTATUS
    WriteWholeFile(
        _In_z_ PCWSTR Path,
        _In_reads_bytes_( Size ) const VOID* Contents,
        _In_ ULONG Size
        ) noexcept;

#if !defined( CRT_KERNEL_MODE )
    [[nodiscard]]
    NTSTATUS
    ToNtPath(
        _In_z_ PCWSTR Win32Path,
        _Out_ Std::WideString& NtPath
        ) noexcept;
#endif
}
