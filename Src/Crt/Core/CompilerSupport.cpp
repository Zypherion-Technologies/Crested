#include "Crt/Core/CompilerSupport.h"
#include "Crt/Text/Console.h"

#if defined( CRT_ABI_MSVC )

INT
__cdecl
_purecall(
    VOID
    )
{
#if defined( CRT_USER_MODE )
    CRT_FAST_FAIL( FAST_FAIL_INVALID_ARG );
#else
    Crt::Print( "Custom: pure virtual function called from %p\n", CRT_RETURN_ADDRESS() );
#endif

    return 0;
}

#else

VOID
__cdecl
__cxa_pure_virtual(
    VOID
    )
{
    CRT_FAST_FAIL( FAST_FAIL_INVALID_ARG );
}

#endif
