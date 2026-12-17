#include "Crt/Startup/CommandLine.h"
#include "Crt/Startup/Startup.h"

CRT_NO_STACK_PROTECTOR
VOID
__cdecl
wmainCRTStartup(
    VOID
    )
{
    INT    ArgumentCount = 0;
    PWSTR* Arguments     = nullptr;

    if ( Crt::InitializeRuntime() == FALSE )
    {
        exit( Crt::InitializationFailureExitCode );
    }

    if ( Crt::ParseCommandLine( GetCommandLineW(), &Arguments, &ArgumentCount ) == FALSE )
    {
        exit( Crt::InitializationFailureExitCode );
    }

    exit( wmain( ArgumentCount, Arguments ) );
}
