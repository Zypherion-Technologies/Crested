#pragma once

#include "Crt/Core/Platform.h"

extern "C"
{
#if defined( CRT_ABI_MSVC )
    INT
    __cdecl
    _purecall(
        VOID
        );
#else
    VOID
    __cdecl
    __cxa_pure_virtual(
        VOID
        );
#endif
}
