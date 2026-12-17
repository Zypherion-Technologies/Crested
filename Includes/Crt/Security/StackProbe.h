#pragma once

#include "Crt/Core/Platform.h"

extern "C"
{
#if defined( CRT_ABI_MSVC ) && defined( CRT_ARCH_X64 )
    VOID
    __chkstk(
        VOID
        );
#elif defined( CRT_ABI_MSVC )
    VOID
    _chkstk(
        VOID
        );
#else
    VOID
    ___chkstk_ms(
        VOID
        );
#endif
}
