#include "Crt/Security/LoadConfig.h"

#if defined( CRT_ABI_MSVC )

typedef VOID( __cdecl* GuardRoutine )( VOID );

#define CRT_LOAD_CONFIG_OFFSET( Field ) FIELD_OFFSET( IMAGE_LOAD_CONFIG_DIRECTORY, Field )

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
    UCHAR       Tail[ sizeof( IMAGE_LOAD_CONFIG_DIRECTORY ) - CRT_LOAD_CONFIG_OFFSET( GuardXFGCheckFunctionPointer ) ];
};

#define CRT_CHECK_LOAD_CONFIG_FIELD( Field )                                         \
    static_assert(                                                                   \
        FIELD_OFFSET( LoadConfiguration, Field ) == CRT_LOAD_CONFIG_OFFSET( Field ), \
        "The layout of " #Field " differs."                                          \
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
static_assert( sizeof( LoadConfiguration ) == sizeof( IMAGE_LOAD_CONFIG_DIRECTORY ), "The size differs." );
static_assert(
    sizeof( ULONG ) + sizeof( IMAGE_LOAD_CONFIG_CODE_INTEGRITY ) ==
    sizeof( PVOID ) + sizeof( LoadConfiguration::CodeIntegrity )
);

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

    extern UINT_PTR __security_cookie;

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

#if !defined( CRT_MASM )
CRT_NAKED
VOID
__cdecl
CrtGuardCheckNop(
    VOID
    )
{
    __asm__( "retq" );
}

CRT_NAKED
VOID
__cdecl
CrtGuardDispatchNop(
    VOID
    )
{
    __asm__( "jmpq *%rax" );
}
#endif

#pragma section( ".00cfg", read )

extern "C"
{
    __declspec( allocate( ".00cfg" ) ) GuardRoutine __guard_check_icall_fptr = CrtGuardCheckNop;

#if defined( CRT_ARCH_X64 )
    __declspec( allocate( ".00cfg" ) ) GuardRoutine __guard_dispatch_icall_fptr = CrtGuardDispatchNop;
#endif

    extern const LoadConfiguration _load_config_used = {
        .Size                        = sizeof( LoadConfiguration ),
        .Header                      = {},
        .SecurityCookie              = &__security_cookie,
#if defined( CRT_ARCH_X86 )
        .SEHandlerTable              = __safe_se_handler_table,
        .SEHandlerCount              = &__safe_se_handler_count,
#else
        .SEHandlerTable              = nullptr,
        .SEHandlerCount              = nullptr,
#endif
        .GuardCFCheckFunctionPointer = &__guard_check_icall_fptr,
#if defined( CRT_ARCH_X64 )
        .GuardCFDispatchFunctionPointer = &__guard_dispatch_icall_fptr,
#else
        .GuardCFDispatchFunctionPointer = nullptr,
#endif
        .GuardCFFunctionTable           = __guard_fids_table,
        .GuardCFFunctionCount           = &__guard_fids_count,
        .GuardFlags                     = &__guard_flags,
        .CodeIntegrity                  = {},
        .GuardAddressTakenIatEntryTable = __guard_iat_table,
        .GuardAddressTakenIatEntryCount = &__guard_iat_count,
        .GuardLongJumpTargetTable       = __guard_longjmp_table,
        .GuardLongJumpTargetCount       = &__guard_longjmp_count,
        .Middle                         = {},
        .GuardEHContinuationTable       = __guard_eh_cont_table,
        .GuardEHContinuationCount       = &__guard_eh_cont_count,
        .Tail                           = {},
    };
}

bool
Crt::IsControlFlowGuardActive(
    VOID
    )
{
    const volatile GuardRoutine* const Check = &__guard_check_icall_fptr;

    return *Check != &CrtGuardCheckNop;
}

#else

bool
Crt::IsControlFlowGuardActive(
    VOID
    )
{
    return false;
}

#endif
