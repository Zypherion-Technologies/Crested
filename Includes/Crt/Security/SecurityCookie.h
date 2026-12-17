#pragma once

#include "Crt/Core/Platform.h"

namespace Crt
{
#if defined( CRT_ARCH_X64 )
    inline constexpr UINT_PTR DefaultSecurityCookie = 0x00002B992DDFA232ULL;
    inline constexpr UINT_PTR SecurityCookieMask    = 0x0000FFFFFFFFFFFFULL;
#else
    inline constexpr UINT_PTR DefaultSecurityCookie = 0xBB40E64EUL;
#endif
}

extern "C"
{
    extern UINT_PTR __security_cookie;

    VOID
    __cdecl
    __security_init_cookie(
        VOID
        );

#if defined( CRT_ABI_MSVC ) && defined( CRT_ARCH_X86 )
    VOID
    __fastcall
    __security_check_cookie(
        _In_ UINT_PTR StackCookie
        );
#elif defined( CRT_ABI_MSVC )
    VOID
    __cdecl
    __security_check_cookie(
        _In_ UINT_PTR StackCookie
        );
#endif

#if defined( CRT_ABI_MSVC ) && defined( CRT_ARCH_X64 )
    EXCEPTION_DISPOSITION
    __cdecl
    __GSHandlerCheck(
        _In_ PEXCEPTION_RECORD ExceptionRecord,
        _In_ PVOID EstablisherFrame,
        _Inout_ PCONTEXT ContextRecord,
        _Inout_ struct _DISPATCHER_CONTEXT* DispatcherContext
        );
#endif

#if defined( CRT_ABI_MSVC )
    DECLSPEC_NORETURN
    VOID
    __cdecl
    __report_rangecheckfailure(
        VOID
        );
#else
    extern UINT_PTR __stack_chk_guard;

    DECLSPEC_NORETURN
    VOID
    __cdecl
    __stack_chk_fail(
        VOID
        );
#endif
}
