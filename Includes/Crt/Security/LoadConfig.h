#pragma once

#include "Crt/Core/Platform.h"
#include "Crt/Security/SecurityCookie.h"

#if defined( CRT_ABI_MSVC )
#if defined( CRT_ARCH_X86 )
#pragma comment( linker, "/include:__load_config_used" )
#else
#pragma comment( linker, "/include:_load_config_used" )
#endif
#endif

namespace Crt
{
    bool
    IsControlFlowGuardActive(
        VOID
        );
}

#if defined( CRT_ABI_MSVC )

extern "C"
{
    VOID
    __cdecl
    CrtGuardCheckNop(
        VOID
        );

#if defined( CRT_ARCH_X64 )
    VOID
    __cdecl
    CrtGuardDispatchNop(
        VOID
        );
#endif

    extern PVOID __guard_fids_table[];
    extern UCHAR __guard_fids_count;
    extern UCHAR __guard_flags;
    extern PVOID __guard_iat_table[];
    extern UCHAR __guard_iat_count;
    extern PVOID __guard_longjmp_table[];
    extern UCHAR __guard_longjmp_count;
    extern PVOID __guard_eh_cont_table[];
    extern UCHAR __guard_eh_cont_count;

#if defined( CRT_ARCH_X86 )
    extern PVOID __safe_se_handler_table[];
    extern UCHAR __safe_se_handler_count;
#endif
}

#define CRT_LOAD_CONFIG_OFFSET( Field ) FIELD_OFFSET( IMAGE_LOAD_CONFIG_DIRECTORY, Field )

namespace Crt::Internal
{
    using GuardRoutine = VOID( __cdecl* )( VOID );

    struct LoadConfiguration
    {
        ULONG       Size;
        UCHAR       Header[ CRT_LOAD_CONFIG_OFFSET( SecurityCookie ) - sizeof( ULONG ) ];
        const VOID* SecurityCookie;
        const VOID* SEHandlerTable;
        const VOID* SEHandlerCount;
        const VOID* GuardCFCheckFunctionPointer;
        const VOID* GuardCFDispatchFunctionPointer;
        const VOID* GuardCFFunctionTable;
        const VOID* GuardCFFunctionCount;
        const VOID* GuardFlags;
        UCHAR       CodeIntegrity
            [ CRT_LOAD_CONFIG_OFFSET( GuardAddressTakenIatEntryTable ) -
                CRT_LOAD_CONFIG_OFFSET( GuardFlags ) -
                sizeof( PVOID ) ];
        const VOID* GuardAddressTakenIatEntryTable;
        const VOID* GuardAddressTakenIatEntryCount;
        const VOID* GuardLongJumpTargetTable;
        const VOID* GuardLongJumpTargetCount;
        UCHAR
        Middle[ CRT_LOAD_CONFIG_OFFSET( GuardEHContinuationTable ) - CRT_LOAD_CONFIG_OFFSET( DynamicValueRelocTable ) ];
        const VOID* GuardEHContinuationTable;
        const VOID* GuardEHContinuationCount;
        UCHAR Tail[ sizeof( IMAGE_LOAD_CONFIG_DIRECTORY ) - CRT_LOAD_CONFIG_OFFSET( GuardXFGCheckFunctionPointer ) ];
    };
}

#define CRT_CHECK_LOAD_CONFIG_FIELD( Field )                                                        \
    static_assert(                                                                                  \
        FIELD_OFFSET( Crt::Internal::LoadConfiguration, Field ) == CRT_LOAD_CONFIG_OFFSET( Field ), \
        "The layout of " #Field " differs."                                                         \
    )

CRT_CHECK_LOAD_CONFIG_FIELD( SecurityCookie );
CRT_CHECK_LOAD_CONFIG_FIELD( SEHandlerTable );
CRT_CHECK_LOAD_CONFIG_FIELD( SEHandlerCount );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardCFCheckFunctionPointer );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardCFDispatchFunctionPointer );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardCFFunctionTable );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardCFFunctionCount );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardFlags );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardAddressTakenIatEntryTable );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardAddressTakenIatEntryCount );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardLongJumpTargetTable );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardLongJumpTargetCount );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardEHContinuationTable );
CRT_CHECK_LOAD_CONFIG_FIELD( GuardEHContinuationCount );
static_assert(
    sizeof( Crt::Internal::LoadConfiguration ) == sizeof( IMAGE_LOAD_CONFIG_DIRECTORY ),
    "The size differs."
);
static_assert(
    sizeof( ULONG ) + sizeof( IMAGE_LOAD_CONFIG_CODE_INTEGRITY ) ==
    sizeof( PVOID ) + sizeof( Crt::Internal::LoadConfiguration::CodeIntegrity )
);

#endif
