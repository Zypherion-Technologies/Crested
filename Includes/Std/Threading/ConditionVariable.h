#pragma once

#include "Std/Threading/LockGuard.h"
#include "Std/Threading/Mutex.h"

namespace Std
{
    class ConditionVariable
    {
    public:
#if defined( CRT_KERNEL_MODE )
        using NativeHandleType = PKSEMAPHORE;

        ConditionVariable(
            VOID
            ) noexcept;
#else
        using NativeHandleType = PCONDITION_VARIABLE;

        constexpr ConditionVariable(
            VOID
            ) noexcept :
            NativeVariable()
        {
        }
#endif

        ConditionVariable(
            _In_ const ConditionVariable& Other
            ) = delete;

        ConditionVariable&
        operator=(
            _In_ const ConditionVariable& Other
            ) = delete;

        VOID
        NotifyOne(
            VOID
            ) noexcept;

        VOID
        NotifyAll(
            VOID
            ) noexcept;

        VOID
        Wait(
            _Inout_ UniqueLock< Mutex >& Lock
            ) noexcept;

        template< typename Predicate >
        VOID
        Wait(
            _Inout_ UniqueLock< Mutex >& Lock,
            _In_ Predicate Condition
            )
        {
            while ( !Condition() )
            {
                Wait( Lock );
            }
        }

        [[nodiscard]]
        bool
        WaitFor(
            _Inout_ UniqueLock< Mutex >& Lock,
            _In_ ULONG Milliseconds
            ) noexcept;

        template< typename Predicate >
        [[nodiscard]]
        bool
        WaitFor(
            _Inout_ UniqueLock< Mutex >& Lock,
            _In_ ULONG Milliseconds,
            _In_ Predicate Condition
            )
        {
            const ULONG64 Deadline = CurrentMilliseconds() + Milliseconds;

            while ( !Condition() )
            {
                const ULONG64 Now = CurrentMilliseconds();

                if ( Now >= Deadline || !WaitFor( Lock, static_cast< ULONG >( Deadline - Now ) ) )
                {
                    return Condition();
                }
            }

            return true;
        }

        [[nodiscard]]
        NativeHandleType
        NativeHandle(
            VOID
            ) noexcept;

    private:
        [[nodiscard]]
        static ULONG64
        CurrentMilliseconds(
            VOID
            ) noexcept;

#if defined( CRT_KERNEL_MODE )
        KSEMAPHORE    NativeVariable;
        volatile LONG Waiters;
#else
        CONDITION_VARIABLE NativeVariable;
#endif
    };
}
