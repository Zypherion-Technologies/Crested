#include "Std/Threading/ConditionVariable.h"

#if defined( CRT_KERNEL_MODE )

Std::ConditionVariable::ConditionVariable(
    VOID
    ) noexcept :
    Waiters( 0 )
{
    KeInitializeSemaphore( &NativeVariable, 0, MAXLONG );
}

VOID
Std::ConditionVariable::NotifyOne(
    VOID
    ) noexcept
{
    LONG Count = Waiters;

    while ( Count > 0 )
    {
        const LONG Observed = InterlockedCompareExchange( &Waiters, Count - 1, Count );

        if ( Observed == Count )
        {
            KeReleaseSemaphore( &NativeVariable, IO_NO_INCREMENT, 1, FALSE );
            return;
        }

        Count = Observed;
    }
}

VOID
Std::ConditionVariable::NotifyAll(
    VOID
    ) noexcept
{
    const LONG Count = InterlockedExchange( &Waiters, 0 );

    if ( Count > 0 )
    {
        KeReleaseSemaphore( &NativeVariable, IO_NO_INCREMENT, Count, FALSE );
    }
}

VOID
Std::ConditionVariable::Wait(
    _Inout_ UniqueLock< Mutex >& Lock
    ) noexcept
{
    if ( KeGetCurrentIrql() > APC_LEVEL )
    {
        return;
    }

    InterlockedIncrement( &Waiters );

    Lock.Unlock();
    KeWaitForSingleObject( &NativeVariable, Executive, KernelMode, FALSE, nullptr );
    Lock.Lock();
}

bool
Std::ConditionVariable::WaitFor(
    _Inout_ UniqueLock< Mutex >& Lock,
    _In_ ULONG Milliseconds
    ) noexcept
{
    constexpr ULONG Infinite = 0xFFFFFFFF;

    if ( KeGetCurrentIrql() > APC_LEVEL )
    {
        return false;
    }

    LARGE_INTEGER Timeout;

    Timeout.QuadPart = -10000LL * static_cast< LONG64 >( Milliseconds );

    InterlockedIncrement( &Waiters );

    Lock.Unlock();

    const NTSTATUS Status = KeWaitForSingleObject(
        &NativeVariable,
        Executive,
        KernelMode,
        FALSE,
        Milliseconds == Infinite ? nullptr : &Timeout
    );

    if ( Status == STATUS_TIMEOUT )
    {
        LONG Count = Waiters;

        while ( Count > 0 )
        {
            const LONG Observed = InterlockedCompareExchange( &Waiters, Count - 1, Count );

            if ( Observed == Count )
            {
                break;
            }

            Count = Observed;
        }
    }

    Lock.Lock();

    return Status != STATUS_TIMEOUT;
}

ULONG64
Std::ConditionVariable::CurrentMilliseconds(
    VOID
    ) noexcept
{
    return KeQueryInterruptTime() / 10000;
}

#else

VOID
Std::ConditionVariable::NotifyOne(
    VOID
    ) noexcept
{
    WakeConditionVariable( &NativeVariable );
}

VOID
Std::ConditionVariable::NotifyAll(
    VOID
    ) noexcept
{
    WakeAllConditionVariable( &NativeVariable );
}

VOID
Std::ConditionVariable::Wait(
    _Inout_ UniqueLock< Mutex >& Lock
    ) noexcept
{
    SleepConditionVariableSRW( &NativeVariable, Lock.GetMutex()->NativeHandle(), INFINITE, 0 );
}

bool
Std::ConditionVariable::WaitFor(
    _Inout_ UniqueLock< Mutex >& Lock,
    _In_ ULONG Milliseconds
    ) noexcept
{
    return SleepConditionVariableSRW( &NativeVariable, Lock.GetMutex()->NativeHandle(), Milliseconds, 0 ) != FALSE;
}

ULONG64
Std::ConditionVariable::CurrentMilliseconds(
    VOID
    ) noexcept
{
    return GetTickCount64();
}

#endif

Std::ConditionVariable::NativeHandleType
Std::ConditionVariable::NativeHandle(
    VOID
    ) noexcept
{
    return &NativeVariable;
}
