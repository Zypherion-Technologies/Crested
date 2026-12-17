#include "Crt/Security/LoadConfig.h"

#if defined( CRT_ABI_MSVC )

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
    __declspec( allocate( ".00cfg" ) ) Crt::Internal::GuardRoutine __guard_check_icall_fptr = CrtGuardCheckNop;

#if defined( CRT_ARCH_X64 )
    __declspec( allocate( ".00cfg" ) ) Crt::Internal::GuardRoutine __guard_dispatch_icall_fptr = CrtGuardDispatchNop;
#endif

    extern const Crt::Internal::LoadConfiguration _load_config_used = {
        .Size                        = sizeof( Crt::Internal::LoadConfiguration ),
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
    const volatile Crt::Internal::GuardRoutine* const Check = &__guard_check_icall_fptr;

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
