#include "Crt/Security/SecurityCookie.h"

UINT_PTR __security_cookie = Crt::DefaultSecurityCookie;

#if defined( CRT_ABI_GNU )
UINT_PTR __stack_chk_guard = Crt::DefaultSecurityCookie;
#endif

CRT_NO_STACK_PROTECTOR
VOID
__cdecl
__security_init_cookie(
    VOID
    )
{
    if ( __security_cookie != Crt::DefaultSecurityCookie )
    {
        return;
    }

    ULONG64 Entropy = __rdtsc();

#if defined( CRT_KERNEL_MODE )
    Entropy ^= static_cast< ULONG64 >( KeQueryPerformanceCounter( nullptr ).QuadPart );
    Entropy ^= static_cast< ULONG64 >( HandleToULong( PsGetCurrentProcessId() ) ) << 32;
    Entropy ^= static_cast< ULONG64 >( HandleToULong( PsGetCurrentThreadId() ) );
    Entropy ^= KeQueryInterruptTime() << 16;
#else
    LARGE_INTEGER PerformanceCounter;
    QueryPerformanceCounter( &PerformanceCounter );

    Entropy ^= static_cast< ULONG64 >( PerformanceCounter.QuadPart );
    Entropy ^= static_cast< ULONG64 >( GetCurrentProcessId() ) << 32;
    Entropy ^= static_cast< ULONG64 >( GetCurrentThreadId() );
    Entropy ^= GetTickCount64() << 16;
#endif

    Entropy ^= reinterpret_cast< ULONG_PTR >( &Entropy );

#if defined( CRT_ARCH_X64 )
    UINT_PTR Cookie = static_cast< UINT_PTR >( Entropy ) & Crt::SecurityCookieMask;
#else
    UINT_PTR Cookie = static_cast< UINT_PTR >( Entropy ^ ( Entropy >> 32 ) );
#endif

    if ( Cookie == 0 || Cookie == Crt::DefaultSecurityCookie )
    {
        Cookie = Crt::DefaultSecurityCookie + 1;
    }

    __security_cookie = Cookie;

#if defined( CRT_ABI_GNU )
    __stack_chk_guard = Cookie;
#endif
}

#if defined( CRT_ABI_MSVC )

#if !defined( CRT_MASM ) && defined( CRT_ARCH_X64 )

CRT_NAKED
VOID
__cdecl
__security_check_cookie(
    _In_ UINT_PTR
    )
{
    __asm__( "cmpq __security_cookie(%rip), %rcx\n\t"
             "jne 1f\n\t"
             "retq\n"
             "1:\n\t"
             "movl $2, %ecx\n\t"
             "int $0x29\n\t" );
}

#endif

#if defined( CRT_ARCH_X64 ) && !defined( CRT_KERNEL_MODE )

EXCEPTION_DISPOSITION
__cdecl
__GSHandlerCheck(
    _In_ PEXCEPTION_RECORD ExceptionRecord,
    _In_ PVOID EstablisherFrame,
    _Inout_ PCONTEXT ContextRecord,
    _Inout_ struct _DISPATCHER_CONTEXT* DispatcherContext
    )
{
    UNREFERENCED_PARAMETER( ExceptionRecord );
    UNREFERENCED_PARAMETER( EstablisherFrame );
    UNREFERENCED_PARAMETER( ContextRecord );
    UNREFERENCED_PARAMETER( DispatcherContext );

    return ExceptionContinueSearch;
}

#endif

VOID
__cdecl
__report_rangecheckfailure(
    VOID
    )
{
    CRT_FAST_FAIL( FAST_FAIL_RANGE_CHECK_FAILURE );
}

#else

VOID
__cdecl
__stack_chk_fail(
    VOID
    )
{
    CRT_FAST_FAIL( FAST_FAIL_STACK_COOKIE_CHECK_FAILURE );
}

#endif
