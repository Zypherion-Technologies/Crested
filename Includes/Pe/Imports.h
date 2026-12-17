#pragma once

#include "Crt/Core/Platform.h"

namespace Pe
{
    struct ImportEntry
    {
        PCSTR  ModuleName;
        PCSTR  ProcedureName;
        ULONG  Ordinal;
        ULONG  SlotRva;
        PVOID* Slot;
    };

    using ImportCallback = BOOLEAN ( * )( _In_ const ImportEntry& Entry, _In_opt_ PVOID Context );

    VOID
    EnumerateImports(
        _In_ PVOID ImageBase,
        _In_ ImportCallback Callback,
        _In_opt_ PVOID Context
        ) noexcept;

    [[nodiscard]]
    PVOID*
    FindImportSlot(
        _In_ PVOID ImageBase,
        _In_z_ PCSTR ModuleName,
        _In_z_ PCSTR ProcedureName
        ) noexcept;

    [[nodiscard]]
    BOOLEAN
    BindImports(
        _In_ PVOID ImageBase
        ) noexcept;
}
