#pragma once

#include "Crt/Core/Platform.h"

namespace Crt
{
    using VoidFunction    = VOID( __cdecl* )( VOID );
    using IntegerFunction = INT( __cdecl* )( VOID );

    VOID
    RunEarlyInitializers(
        VOID
        );

    BOOLEAN
    RunInitializers(
        VOID
        );

    VOID
    RunTerminators(
        VOID
        );
}

extern "C"
{
    INT
    __cdecl
    atexit(
        _In_ Crt::VoidFunction Function
        );

#if defined( CRT_ABI_GNU )
    extern Crt::VoidFunction __CTOR_LIST__[];
    extern Crt::VoidFunction __DTOR_LIST__[];

    VOID
    __cdecl
    __main(
        VOID
        );
#endif
}
