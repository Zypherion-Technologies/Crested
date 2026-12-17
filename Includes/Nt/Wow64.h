#pragma once

#include "Crt/Core/Platform.h"

namespace Nt
{
    [[nodiscard]]
    USHORT
    GetProcessMachine(
        VOID
        ) noexcept;

    [[nodiscard]]
    USHORT
    GetNativeMachine(
        VOID
        ) noexcept;

    [[nodiscard]]
    BOOLEAN
    IsWow64Process(
        VOID
        ) noexcept;
}
