#pragma once

#include "Crt/Core/Platform.h"

namespace Std
{
    class SharedMutex
    {
    public:
#if defined( CRT_KERNEL_MODE )
        using NativeHandleType = PERESOURCE;

        SharedMutex(
            VOID
            ) noexcept;

        ~SharedMutex(
            VOID
            );
#else
        using NativeHandleType = PSRWLOCK;

        constexpr SharedMutex(
            VOID
            ) noexcept :
            NativeLock()
        {
        }
#endif

        SharedMutex(
            _In_ const SharedMutex& Other
            ) = delete;

        SharedMutex&
        operator=(
            _In_ const SharedMutex& Other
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

        VOID
        LockShared(
            VOID
            ) noexcept;

        [[nodiscard]]
        bool
        TryLockShared(
            VOID
            ) noexcept;

        VOID
        UnlockShared(
            VOID
            ) noexcept;

        [[nodiscard]]
        NativeHandleType
        NativeHandle(
            VOID
            ) noexcept;

    private:
#if defined( CRT_KERNEL_MODE )
        ERESOURCE NativeLock;
#else
        SRWLOCK NativeLock;
#endif
    };
}
