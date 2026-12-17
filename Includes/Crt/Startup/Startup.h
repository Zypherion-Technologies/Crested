#pragma once

#include "Crt/Core/Platform.h"

namespace Crt
{
    inline constexpr INT InitializationFailureExitCode = 255;

    BOOLEAN
    InitializeRuntime(
        VOID
        );
}

extern "C"
{
    INT
    __cdecl
    wmain(
        _In_ INT ArgumentCount,
        _In_reads_( ArgumentCount ) PWSTR* Arguments
        );

    VOID
    __cdecl
    mainCRTStartup(
        VOID
        );

    VOID
    __cdecl
    wmainCRTStartup(
        VOID
        );

    DECLSPEC_NORETURN
    VOID
    __cdecl
    exit(
        _In_ INT ExitCode
        ) CRT_LIBRARY_NOTHROW;

    DECLSPEC_NORETURN
    VOID
    __cdecl
    abort(
        VOID
        );
}
