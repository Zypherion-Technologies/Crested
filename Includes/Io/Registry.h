#pragma once

#include "Io/Native.h"
#include "Std/Containers/Vector.h"
#include "Std/Text/String.h"

namespace Io
{
    using RegistryKeyCallback   = BOOLEAN ( * )( _In_z_ PCWSTR Name, _In_opt_ PVOID Context );
    using RegistryValueCallback = BOOLEAN ( * )( _In_z_ PCWSTR Name, _In_ ULONG Type, _In_opt_ PVOID Context );

    class RegistryKey
    {
    public:
        constexpr RegistryKey(
            VOID
            ) noexcept :
            Handle( nullptr )
        {
        }

        RegistryKey(
            _Inout_ RegistryKey&& Other
            ) noexcept;

        RegistryKey&
        operator=(
            _Inout_ RegistryKey&& Other
            ) noexcept;

        RegistryKey(
            _In_ const RegistryKey& Other
            ) = delete;

        RegistryKey&
        operator=(
            _In_ const RegistryKey& Other
            ) = delete;

        ~RegistryKey(
            VOID
            );

        [[nodiscard]]
        NTSTATUS
        Open(
            _In_z_ PCWSTR Path,
            _In_ ACCESS_MASK Access
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        Open(
            _In_ const RegistryKey& Parent,
            _In_z_ PCWSTR Name,
            _In_ ACCESS_MASK Access
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        Create(
            _In_z_ PCWSTR Path,
            _In_ ACCESS_MASK Access,
            _In_ ULONG Options,
            _Out_opt_ PBOOLEAN Created
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        Create(
            _In_ const RegistryKey& Parent,
            _In_z_ PCWSTR Name,
            _In_ ACCESS_MASK Access,
            _In_ ULONG Options,
            _Out_opt_ PBOOLEAN Created
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        OpenCurrentUser(
            _In_ ACCESS_MASK Access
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
        SetValue(
            _In_opt_z_ PCWSTR Name,
            _In_ ULONG Type,
            _In_reads_bytes_opt_( Size ) const VOID* Data,
            _In_ ULONG Size
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        SetDword(
            _In_opt_z_ PCWSTR Name,
            _In_ ULONG Value
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        SetQword(
            _In_opt_z_ PCWSTR Name,
            _In_ ULONG64 Value
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        SetString(
            _In_opt_z_ PCWSTR Name,
            _In_z_ PCWSTR Value
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        QueryValue(
            _In_opt_z_ PCWSTR Name,
            _Out_opt_ PULONG Type,
            _Out_ Std::Vector< UCHAR >& Data
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        QueryDword(
            _In_opt_z_ PCWSTR Name,
            _Out_ PULONG Value
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        QueryQword(
            _In_opt_z_ PCWSTR Name,
            _Out_ ULONG64* Value
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        QueryString(
            _In_opt_z_ PCWSTR Name,
            _Out_ Std::WideString& Value
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        DeleteValue(
            _In_opt_z_ PCWSTR Name
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        DeleteKey(
            VOID
            ) noexcept;

        [[nodiscard]]
        NTSTATUS
        EnumerateSubkeys(
            _In_ RegistryKeyCallback Callback,
            _In_opt_ PVOID Context
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        EnumerateValues(
            _In_ RegistryValueCallback Callback,
            _In_opt_ PVOID Context
            ) const noexcept;

        [[nodiscard]]
        NTSTATUS
        Flush(
            VOID
            ) noexcept;

    private:
        [[nodiscard]]
        NTSTATUS
        OpenOrCreate(
            _In_opt_ HANDLE Root,
            _In_z_ PCWSTR Path,
            _In_ ACCESS_MASK Access,
            _In_ BOOLEAN Create,
            _In_ ULONG Options,
            _Out_opt_ PBOOLEAN Created
            ) noexcept;

        HANDLE Handle;
    };
}
