#pragma once

#include "Crt/Core/Platform.h"

namespace Std
{
    class Mutex
    {
    public:
#if defined( CRT_KERNEL_MODE )
        using NativeHandleType = PKEVENT;

        Mutex(
            VOID
            ) noexcept;
#else
        using NativeHandleType = PSRWLOCK;

        constexpr Mutex(
            VOID
            ) noexcept :
            NativeLock()
        {
        }
#endif

        Mutex(
            _In_ const Mutex& Other
            ) = delete;

        Mutex&
        operator=(
            _In_ const Mutex& Other
            ) = delete;

        VOID
        Lock(
            VOID
            ) noexcept;

        [[nodiscard]]
        bool
        TryLock(
            VOID
            ) noexcept;

        VOID
        Unlock(
            VOID
            ) noexcept;

        [[nodiscard]]
        NativeHandleType
        NativeHandle(
            VOID
            ) noexcept;

    private:
#if defined( CRT_KERNEL_MODE )
        KEVENT NativeLock;
        bool   InCriticalRegion = false;
#else
        SRWLOCK NativeLock;
#endif
    };
}
