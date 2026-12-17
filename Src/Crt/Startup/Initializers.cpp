#include "Crt/Startup/Initializers.h"
#include "Crt/Memory/Heap.h"

#if defined( CRT_ABI_MSVC )

#pragma section( ".CRT$XBA", long, read )
#pragma section( ".CRT$XBZ", long, read )
#pragma section( ".CRT$XIA", long, read )
#pragma section( ".CRT$XIZ", long, read )
#pragma section( ".CRT$XCA", long, read )
#pragma section( ".CRT$XCZ", long, read )
#pragma comment( linker, "/merge:.CRT=.rdata" )

__declspec( allocate( ".CRT$XBA" ) ) static Crt::VoidFunction    EarlyBegin[]        = { nullptr };
__declspec( allocate( ".CRT$XBZ" ) ) static Crt::VoidFunction    EarlyEnd[]          = { nullptr };
__declspec( allocate( ".CRT$XIA" ) ) static Crt::IntegerFunction InitializersBegin[] = { nullptr };
__declspec( allocate( ".CRT$XIZ" ) ) static Crt::IntegerFunction InitializersEnd[]   = { nullptr };
__declspec( allocate( ".CRT$XCA" ) ) static Crt::VoidFunction    ConstructorsBegin[] = { nullptr };
__declspec( allocate( ".CRT$XCZ" ) ) static Crt::VoidFunction    ConstructorsEnd[]   = { nullptr };

#endif

static volatile LONG      InitializersStarted;
static Crt::VoidFunction* ExitFunctions;
static SIZE_T             ExitFunctionCount;
static SIZE_T             ExitFunctionCapacity;
static volatile LONG      ExitLock;

static VOID
AcquireExitLock(
    VOID
    )
{
    while ( _InterlockedCompareExchange( &ExitLock, 1, 0 ) != 0 )
    {
        YieldProcessor();
    }
}

static VOID
ReleaseExitLock(
    VOID
    )
{
    _InterlockedExchange( &ExitLock, 0 );
}

CRT_NO_STACK_PROTECTOR
VOID
Crt::RunEarlyInitializers(
    VOID
    )
{
#if defined( CRT_ABI_MSVC )
    for ( Crt::VoidFunction* Entry = EarlyBegin; Entry < EarlyEnd; Entry++ )
    {
        if ( *Entry != nullptr )
        {
            ( *Entry )();
        }
    }
#endif
}

BOOLEAN
Crt::RunInitializers(
    VOID
    )
{
    if ( _InterlockedExchange( &InitializersStarted, 1 ) != 0 )
    {
        return TRUE;
    }

#if defined( CRT_ABI_MSVC )
    for ( Crt::IntegerFunction* Entry = InitializersBegin; Entry < InitializersEnd; Entry++ )
    {
        if ( *Entry != nullptr && ( *Entry )() != 0 )
        {
            return FALSE;
        }
    }

    for ( Crt::VoidFunction* Entry = ConstructorsBegin; Entry < ConstructorsEnd; Entry++ )
    {
        if ( *Entry != nullptr )
        {
            ( *Entry )();
        }
    }
#else
    SIZE_T Count = 0;

    while ( __CTOR_LIST__[ Count + 1 ] != nullptr )
    {
        Count++;
    }

    for ( SIZE_T Index = Count; Index != 0; Index-- )
    {
        __CTOR_LIST__[ Index ]();
    }
#endif

    return TRUE;
}

VOID
Crt::RunTerminators(
    VOID
    )
{
    for ( ;; )
    {
        Crt::VoidFunction Function = nullptr;

        AcquireExitLock();

        if ( ExitFunctionCount != 0 )
        {
            ExitFunctionCount--;
            Function = ExitFunctions[ ExitFunctionCount ];
        }

        ReleaseExitLock();

        if ( Function == nullptr )
        {
            break;
        }

        Function();
    }

#if defined( CRT_ABI_GNU )
    for ( SIZE_T Index = 1; __DTOR_LIST__[ Index ] != nullptr; Index++ )
    {
        __DTOR_LIST__[ Index ]();
    }
#endif

    AcquireExitLock();

    free( ExitFunctions );

    ExitFunctions        = nullptr;
    ExitFunctionCapacity = 0;

    ReleaseExitLock();
}

INT
__cdecl
atexit(
    _In_ Crt::VoidFunction Function
    )
{
    if ( Function == nullptr )
    {
        return -1;
    }

    AcquireExitLock();

    if ( ExitFunctionCount == ExitFunctionCapacity )
    {
        const SIZE_T NewCapacity = ExitFunctionCapacity != 0 ? ExitFunctionCapacity * 2 : 32;
        PVOID        NewTable    = realloc( ExitFunctions, NewCapacity * sizeof( Crt::VoidFunction ) );

        if ( NewTable == nullptr )
        {
            ReleaseExitLock();
            return -1;
        }

        ExitFunctions        = static_cast< Crt::VoidFunction* >( NewTable );
        ExitFunctionCapacity = NewCapacity;
    }

    ExitFunctions[ ExitFunctionCount ] = Function;
    ExitFunctionCount++;

    ReleaseExitLock();

    return 0;
}

#if defined( CRT_ABI_GNU )

VOID
__cdecl
__main(
    VOID
    )
{
    Crt::RunInitializers();
}

#endif
