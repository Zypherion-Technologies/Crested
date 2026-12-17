#include "Crt/Startup/CommandLine.h"
#include "Crt/Startup/Startup.h"

INT
__cdecl
main(
    _In_ INT ArgumentCount,
    _In_reads_( ArgumentCount ) PSTR* Arguments
    );

CRT_NO_STACK_PROTECTOR
VOID
__cdecl
mainCRTStartup(
    VOID
    )
{
    INT    ArgumentCount   = 0;
    PWSTR* WideArguments   = nullptr;
    PSTR*  NarrowArguments = nullptr;

    if ( Crt::InitializeRuntime() == FALSE )
    {
        exit( Crt::InitializationFailureExitCode );
    }

    if ( Crt::ParseCommandLine( GetCommandLineW(), &WideArguments, &ArgumentCount ) == FALSE )
    {
        exit( Crt::InitializationFailureExitCode );
    }

    if ( Crt::ConvertArgumentsToNarrow( WideArguments, ArgumentCount, &NarrowArguments ) == FALSE )
    {
        exit( Crt::InitializationFailureExitCode );
    }

    exit( main( ArgumentCount, NarrowArguments ) );
}
