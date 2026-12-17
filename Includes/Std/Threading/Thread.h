#pragma once

#include "Crt/Memory/New.h"
#include "Std/Memory/UniquePointer.h"

namespace Std::Internal
{
#if defined( CRT_KERNEL_MODE )
    using ThreadRoutine = PKSTART_ROUTINE;
#else
    using ThreadRoutine = LPTHREAD_START_ROUTINE;
#endif

    template< typename Function >
    struct ThreadState
    {
        Function Routine;

#if defined( CRT_KERNEL_MODE )
        static VOID
        Run(
            _In_ PVOID Context
            )
        {
            UniquePointer< ThreadState > State( static_cast< ThreadState* >( Context ) );

            State->Routine();
        }
#else
        static ULONG
        WINAPI
        Run(
            _In_ PVOID Context
            )
        {
            UniquePointer< ThreadState > State( static_cast< ThreadState* >( Context ) );

            State->Routine();

            return 0;
        }
#endif
    };
}

namespace Std
{
    class Thread
    {
    public:
        constexpr Thread(
            VOID
            ) noexcept :
            Handle( nullptr ),
            Identifier( 0 )
        {
        }

        Thread(
            _Inout_ Thread&& Other
            ) noexcept;

        Thread(
            _In_ const Thread& Other
            ) = delete;

        ~Thread(
            VOID
            );

        Thread&
        operator=(
            _Inout_ Thread&& Other
            ) noexcept;

        Thread&
        operator=(
            _In_ const Thread& Other
            ) = delete;

        template< typename Function >
        [[nodiscard]]
        bool
        Start(
            _In_ Function&& Routine
            )
        {
            using StateType = Internal::ThreadState< Decay< Function > >;

            if ( IsJoinable() )
            {
                return false;
            }

            StateType* State = new ( std::nothrow ) StateType{ Std::Forward< Function >( Routine ) };

            if ( State == nullptr )
            {
                return false;
            }

            if ( !Launch( &StateType::Run, State ) )
            {
                delete State;
                return false;
            }

            return true;
        }

        bool
        Join(
            VOID
            ) noexcept;

        VOID
        Detach(
            VOID
            ) noexcept;

        [[nodiscard]]
        bool
        IsJoinable(
            VOID
            ) const noexcept;

        [[nodiscard]]
        ULONG
        GetId(
            VOID
            ) const noexcept;

        [[nodiscard]]
        HANDLE
        NativeHandle(
            VOID
            ) const noexcept;

        [[nodiscard]]
        static ULONG
        HardwareConcurrency(
            VOID
            ) noexcept;

    private:
        [[nodiscard]]
        bool
        Launch(
            _In_ Internal::ThreadRoutine Routine,
            _In_ PVOID Context
            ) noexcept;

        HANDLE Handle;
        ULONG  Identifier;
    };
}

namespace Std::ThisThread
{
    [[nodiscard]]
    ULONG
    GetId(
        VOID
        ) noexcept;

    VOID
    YieldExecution(
        VOID
        ) noexcept;

    VOID
    Sleep(
        _In_ ULONG Milliseconds
        ) noexcept;
}
