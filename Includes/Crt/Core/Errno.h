#pragma once

#include "Crt/Core/Platform.h"

#include <errno.h>

extern "C"
{
#if defined( CRT_ABI_MSVC ) && defined( CRT_USER_MODE )
    INT*
    __cdecl
    _errno(
        VOID
        );

    INT
    __cdecl
    _set_errno(
        _In_ INT Value
        );

    INT
    __cdecl
    _get_errno(
        _Out_ INT* Value
        );
#endif
}

namespace Crt
{
    VOID
    SetErrno(
        _In_ INT Value
        ) noexcept;
}
