#pragma once

#include "Crt/Core/Platform.h"

namespace Pe
{
    using ExportCallback =
        BOOLEAN ( * )( _In_z_ PCSTR Name, _In_ ULONG Ordinal, _In_opt_z_ PCSTR Forwarder, _In_opt_ PVOID Context );

    inline constexpr ULONG MaximumForwarderDepth = 8;

    [[nodiscard]]
    PVOID
    FindExport(
        _In_ PVOID ImageBase,
        _In_z_ PCSTR Name
        ) noexcept;

    [[nodiscard]]
    PVOID
    FindExportByOrdinal(
        _In_ PVOID ImageBase,
        _In_ ULONG Ordinal
        ) noexcept;

    [[nodiscard]]
    ULONG
    FindExportRva(
        _In_ PVOID ImageBase,
        _In_z_ PCSTR Name,
        _Out_opt_ PCSTR* Forwarder
        ) noexcept;

    [[nodiscard]]
    ULONG
    FindExportRvaByOrdinal(
        _In_ PVOID ImageBase,
        _In_ ULONG Ordinal,
        _Out_opt_ PCSTR* Forwarder
        ) noexcept;

    VOID
    EnumerateExports(
        _In_ PVOID ImageBase,
        _In_ ExportCallback Callback,
        _In_opt_ PVOID Context
        ) noexcept;

    [[nodiscard]]
    PVOID
    ResolveProcedure(
        _In_z_ PCWSTR ModuleName,
        _In_z_ PCSTR ProcedureName
        ) noexcept;

    template< typename FunctionType >
    [[nodiscard]]
    FunctionType
    ResolveProcedureAs(
        _In_z_ PCWSTR ModuleName,
        _In_z_ PCSTR ProcedureName
        ) noexcept
    {
        return reinterpret_cast< FunctionType >( Pe::ResolveProcedure( ModuleName, ProcedureName ) );
    }
}
