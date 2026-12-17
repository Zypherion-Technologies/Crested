#include "Std/Threading/SharedMutex.h"

#if defined( CRT_KERNEL_MODE )

Std::SharedMutex::SharedMutex(
    VOID
    ) noexcept
{
    ExInitializeResourceLite( &NativeLock );
}

Std::SharedMutex::~SharedMutex(
    VOID
    )
{
    ExDeleteResourceLite( &NativeLock );
}

VOID
Std::SharedMutex::Lock(
    VOID
    ) noexcept
{
    KeEnterCriticalRegion();
    ExAcquireResourceExclusiveLite( &NativeLock, TRUE );
}

bool
Std::SharedMutex::TryLock(
    VOID
    ) noexcept
{
    if ( ExIsResourceAcquiredExclusiveLite( &NativeLock ) != FALSE )
    {
        return false;
    }

    KeEnterCriticalRegion();

    if ( ExAcquireResourceExclusiveLite( &NativeLock, FALSE ) == FALSE )
    {
        KeLeaveCriticalRegion();
        return false;
    }

    return true;
}

VOID
Std::SharedMutex::Unlock(
    VOID
    ) noexcept
{
    ExReleaseResourceLite( &NativeLock );
    KeLeaveCriticalRegion();
}

VOID
Std::SharedMutex::LockShared(
    VOID
    ) noexcept
{
    KeEnterCriticalRegion();
    ExAcquireResourceSharedLite( &NativeLock, TRUE );
}

bool
Std::SharedMutex::TryLockShared(
    VOID
    ) noexcept
{
    if ( ExIsResourceAcquiredExclusiveLite( &NativeLock ) != FALSE )
    {
        return false;
    }

    KeEnterCriticalRegion();

    if ( ExAcquireResourceSharedLite( &NativeLock, FALSE ) == FALSE )
    {
        KeLeaveCriticalRegion();
        return false;
    }

    return true;
}

VOID
Std::SharedMutex::UnlockShared(
    VOID
    ) noexcept
{
    ExReleaseResourceLite( &NativeLock );
    KeLeaveCriticalRegion();
}

#else

VOID
Std::SharedMutex::Lock(
    VOID
    ) noexcept
{
    AcquireSRWLockExclusive( &NativeLock );
}

bool
Std::SharedMutex::TryLock(
    VOID
    ) noexcept
{
    return TryAcquireSRWLockExclusive( &NativeLock ) != FALSE;
}

VOID
Std::SharedMutex::Unlock(
    VOID
    ) noexcept
{
    ReleaseSRWLockExclusive( &NativeLock );
}

VOID
Std::SharedMutex::LockShared(
    VOID
    ) noexcept
{
    AcquireSRWLockShared( &NativeLock );
}

bool
Std::SharedMutex::TryLockShared(
    VOID
    ) noexcept
{
    return TryAcquireSRWLockShared( &NativeLock ) != FALSE;
}

VOID
Std::SharedMutex::UnlockShared(
    VOID
    ) noexcept
{
    ReleaseSRWLockShared( &NativeLock );
}

#endif

Std::SharedMutex::NativeHandleType
Std::SharedMutex::NativeHandle(
    VOID
    ) noexcept
{
    return &NativeLock;
}
