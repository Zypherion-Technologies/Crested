#pragma once

#include "Crt/Startup/Initializers.h"
#include "Pe/ImportResolver.h"

#if defined( CRT_ABI_MSVC ) && defined( CRT_ARCH_X64 ) && defined( CRT_USER_MODE )

#pragma section( ".slots$m", read, write )
#pragma section( ".CRT$XBU", long, read )
#pragma comment( linker, "/merge:.slots=.data" )

constexpr PVOID
PeImportName(
    _In_z_ PCSTR Name
    )
{
    return const_cast< PSTR >( Name );
}

#define PE_RESOLVED_IMPORT( Name ) \
    extern "C" __declspec( selectany ) __declspec( allocate( ".slots$m" ) ) PVOID __imp_##Name = PeImportName( #Name )

// NOLINTBEGIN(misc-definitions-in-headers)
PE_RESOLVED_IMPORT( AcquireSRWLockExclusive );
PE_RESOLVED_IMPORT( AcquireSRWLockShared );
PE_RESOLVED_IMPORT( CloseHandle );
PE_RESOLVED_IMPORT( CreateThread );
PE_RESOLVED_IMPORT( EnterCriticalSection );
PE_RESOLVED_IMPORT( ExitProcess );
PE_RESOLVED_IMPORT( FreeLibrary );
PE_RESOLVED_IMPORT( GetActiveProcessorCount );
PE_RESOLVED_IMPORT( GetCommandLineW );
PE_RESOLVED_IMPORT( GetConsoleMode );
PE_RESOLVED_IMPORT( GetCurrentProcess );
PE_RESOLVED_IMPORT( GetCurrentProcessId );
PE_RESOLVED_IMPORT( GetCurrentThreadId );
PE_RESOLVED_IMPORT( GetFullPathNameW );
PE_RESOLVED_IMPORT( GetModuleHandleW );
PE_RESOLVED_IMPORT( GetProcAddress );
PE_RESOLVED_IMPORT( GetProcessHeap );
PE_RESOLVED_IMPORT( GetStdHandle );
PE_RESOLVED_IMPORT( GetSystemWindowsDirectoryW );
PE_RESOLVED_IMPORT( GetTempPathW );
PE_RESOLVED_IMPORT( GetTickCount64 );
PE_RESOLVED_IMPORT( HeapAlloc );
PE_RESOLVED_IMPORT( HeapFree );
PE_RESOLVED_IMPORT( HeapReAlloc );
PE_RESOLVED_IMPORT( IsWow64Process2 );
PE_RESOLVED_IMPORT( LeaveCriticalSection );
PE_RESOLVED_IMPORT( LoadLibraryExW );
PE_RESOLVED_IMPORT( QueryPerformanceCounter );
PE_RESOLVED_IMPORT( ReleaseSRWLockExclusive );
PE_RESOLVED_IMPORT( ReleaseSRWLockShared );
PE_RESOLVED_IMPORT( Sleep );
PE_RESOLVED_IMPORT( SleepConditionVariableSRW );
PE_RESOLVED_IMPORT( SwitchToThread );
PE_RESOLVED_IMPORT( TryAcquireSRWLockExclusive );
PE_RESOLVED_IMPORT( TryAcquireSRWLockShared );
PE_RESOLVED_IMPORT( VirtualAlloc );
PE_RESOLVED_IMPORT( VirtualFree );
PE_RESOLVED_IMPORT( VirtualProtect );
PE_RESOLVED_IMPORT( WaitForSingleObject );
PE_RESOLVED_IMPORT( WakeAllConditionVariable );
PE_RESOLVED_IMPORT( WakeConditionVariable );
PE_RESOLVED_IMPORT( WideCharToMultiByte );
PE_RESOLVED_IMPORT( WriteConsoleW );
PE_RESOLVED_IMPORT( WriteFile );

extern "C" __declspec( selectany ) __declspec( allocate( ".CRT$XBU" ) ) const Crt::VoidFunction PeResolveImportsEntry =
    Pe::ResolveImportSlots;

// NOLINTEND(misc-definitions-in-headers)

#pragma comment( linker, "/include:PeResolveImportsEntry" )

#else

#define PE_RESOLVED_IMPORT( Name ) static_assert( true )

#endif
