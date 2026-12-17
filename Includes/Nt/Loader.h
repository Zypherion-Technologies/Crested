#pragma once

#include "Crt/Core/Platform.h"

#if defined( CRT_USER_MODE )
#include "Nt/Process.h"
#endif

namespace Nt
{
    inline constexpr SIZE_T MaximumModuleNameLength = 260;

#if defined( CRT_USER_MODE )
    using ModuleCallback = BOOLEAN ( * )( _In_ PLDR_DATA_TABLE_ENTRY Entry, _In_opt_ PVOID Context );

    VOID
    EnumerateModules(
        _In_ ModuleCallback Callback,
        _In_opt_ PVOID Context
        ) noexcept;

    [[nodiscard]]
    UNICODE_STRING
    GetBaseName(
        _In_ PLDR_DATA_TABLE_ENTRY Entry
        ) noexcept;

    [[nodiscard]]
    PLDR_DATA_TABLE_ENTRY
    FindModuleEntry(
        _In_z_ PCWSTR Name
        ) noexcept;

    [[nodiscard]]
    PLDR_DATA_TABLE_ENTRY
    FindModuleEntryByBase(
        _In_ PVOID ImageBase
        ) noexcept;

    [[nodiscard]]
    PVOID
    GetProcessImageBase(
        VOID
        ) noexcept;
#endif

    [[nodiscard]]
    PVOID
    FindModule(
        _In_z_ PCWSTR Name
        ) noexcept;

    [[nodiscard]]
    PVOID
    FindModule(
        _In_z_ PCSTR Name
        ) noexcept;

    [[nodiscard]]
    PVOID
    FindModule(
        _In_z_ PCSTR Name,
        _In_opt_ PVOID ParentImageBase
        ) noexcept;
}
