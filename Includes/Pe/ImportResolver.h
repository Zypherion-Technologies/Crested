#pragma once

#include "Crt/Core/Platform.h"

namespace Pe
{
    VOID
    __cdecl
    ResolveImportSlots(
        VOID
        );
}

#if defined( CRT_ABI_MSVC ) && defined( CRT_ARCH_X64 ) && defined( CRT_USER_MODE )
extern "C"
{
    extern PVOID __imp_EnterCriticalSection;
    extern PVOID __imp_LeaveCriticalSection;
}
#endif
