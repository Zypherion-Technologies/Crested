#pragma once

#include "Std/Core/Utility.h"

namespace Std
{
    template< typename MutexType >
    class LockGuard
    {
    public:
        explicit LockGuard(
            _Inout_ MutexType& Target
            ) :
            Owned( Target )
        {
            Owned.Lock();
        }

        LockGuard(
            _In_ const LockGuard& Other
            ) = delete;

        LockGuard&
        operator=(
            _In_ const LockGuard& Other
            ) = delete;

        ~LockGuard(
            VOID
            )
        {
            Owned.Unlock();
        }

    private:
        MutexType& Owned;
    };

    template< typename MutexType >
    class SharedLockGuard
    {
    public:
        explicit SharedLockGuard(
            _Inout_ MutexType& Target
            ) :
            Owned( Target )
        {
            Owned.LockShared();
        }

        SharedLockGuard(
            _In_ const SharedLockGuard& Other
            ) = delete;

        SharedLockGuard&
        operator=(
            _In_ const SharedLockGuard& Other
            ) = delete;

        ~SharedLockGuard(
            VOID
            )
        {
            Owned.UnlockShared();
        }

    private:
        MutexType& Owned;
    };

    template< typename MutexType >
    class UniqueLock
    {
    public:
        constexpr UniqueLock(
            VOID
            ) noexcept :
            Owned( nullptr ),
            Locked( false )
        {
        }

        explicit UniqueLock(
            _Inout_ MutexType& Target
            ) :
            Owned( &Target ),
            Locked( false )
        {
            Lock();
        }

        UniqueLock(
            _Inout_ UniqueLock&& Other
            ) noexcept :
            Owned( Exchange( Other.Owned, nullptr ) ),
            Locked( Exchange( Other.Locked, false ) )
        {
        }

        UniqueLock(
            _In_ const UniqueLock& Other
            ) = delete;

        ~UniqueLock(
            VOID
            )
        {
            if ( Locked )
            {
                Owned->Unlock();
            }
        }

        UniqueLock&
        operator=(
            _Inout_ UniqueLock&& Other
            ) noexcept
        {
            if ( this != &Other )
            {
                if ( Locked )
                {
                    Owned->Unlock();
                }

                Owned  = Exchange( Other.Owned, nullptr );
                Locked = Exchange( Other.Locked, false );
            }

            return *this;
        }

        UniqueLock&
        operator=(
            _In_ const UniqueLock& Other
            ) = delete;

        VOID
        Lock(
            VOID
            )
        {
            if ( Locked )
            {
                return;
            }

            Owned->Lock();
            Locked = true;
        }

        [[nodiscard]]
        bool
        TryLock(
            VOID
            )
        {
            if ( Locked )
            {
                return false;
            }

            Locked = Owned->TryLock();

            return Locked;
        }

        VOID
        Unlock(
            VOID
            )
        {
            Owned->Unlock();
            Locked = false;
        }

        [[nodiscard]]
        bool
        OwnsLock(
            VOID
            ) const noexcept
        {
            return Locked;
        }

        [[nodiscard]]
        MutexType*
        GetMutex(
            VOID
            ) const noexcept
        {
            return Owned;
        }

        [[nodiscard]]
        MutexType*
        Release(
            VOID
            ) noexcept
        {
            Locked = false;

            return Exchange( Owned, nullptr );
        }

    private:
        MutexType* Owned;
        bool       Locked;
    };
}
