#pragma once

#include "Crt/Core/Platform.h"

#if defined( CRT_ABI_MSVC )
#if defined( CRT_ARCH_X86 )
#pragma comment( linker, "/include:__load_config_used" )
#else
#pragma comment( linker, "/include:_load_config_used" )
#endif
#endif

namespace Crt
{
    bool
    IsControlFlowGuardActive(
        VOID
        );
}
