#include "Crt/Startup/Startup.h"
#include "Crt/Memory/Simd.h"
#include "Crt/Security/LoadConfig.h"
#include "Crt/Security/SecurityCookie.h"
#include "Crt/Startup/Initializers.h"
#include "Crt/Startup/ThreadLocal.h"
#include "Crt/Text/Stdio.h"

CRT_NO_STACK_PROTECTOR
BOOLEAN
Crt::InitializeRuntime(
    VOID
    )
{
    Crt::RunEarlyInitializers();

    __security_init_cookie();

    static_cast< VOID >( Crt::GetSimdLevel() );

    Crt::InitializePrintfOptions();

    return Crt::RunInitializers();
}

VOID
__cdecl
exit(
    _In_ INT ExitCode
    ) CRT_LIBRARY_NOTHROW
{
    Crt::RunThreadLocalDestructors();
    Crt::RunTerminators();

    ExitProcess( static_cast< UINT >( ExitCode ) );
}

VOID
__cdecl
abort(
    VOID
    )
{
    CRT_FAST_FAIL( FAST_FAIL_FATAL_APP_EXIT );
}
