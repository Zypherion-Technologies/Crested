#include "Std/Threading/Mutex.h"

#if defined( CRT_KERNEL_MODE )

Std::Mutex::Mutex(
    VOID
    ) noexcept
{
    KeInitializeEvent( &NativeLock, SynchronizationEvent, TRUE );
}

VOID
Std::Mutex::Lock(
    VOID
    ) noexcept
{
    if ( KeGetCurrentIrql() >= DISPATCH_LEVEL )
    {
        LARGE_INTEGER Timeout;

        Timeout.QuadPart = 0;

        while ( KeWaitForSingleObject( &NativeLock, Executive, KernelMode, FALSE, &Timeout ) != STATUS_SUCCESS )
        {
            YieldProcessor();
        }

        InCriticalRegion = false;
        return;
    }

    KeEnterCriticalRegion();
    KeWaitForSingleObject( &NativeLock, Executive, KernelMode, FALSE, nullptr );

    InCriticalRegion = true;
}

bool
Std::Mutex::TryLock(
    VOID
    ) noexcept
{
    LARGE_INTEGER Timeout;
    const bool    Region = KeGetCurrentIrql() < DISPATCH_LEVEL;

    Timeout.QuadPart = 0;

    if ( Region )
    {
        KeEnterCriticalRegion();
    }

    if ( KeWaitForSingleObject( &NativeLock, Executive, KernelMode, FALSE, &Timeout ) == STATUS_SUCCESS )
    {
        InCriticalRegion = Region;
        return true;
    }

    if ( Region )
    {
        KeLeaveCriticalRegion();
    }

    return false;
}

VOID
Std::Mutex::Unlock(
    VOID
    ) noexcept
{
    const bool Region = InCriticalRegion;

    KeSetEvent( &NativeLock, IO_NO_INCREMENT, FALSE );

    if ( Region )
    {
        KeLeaveCriticalRegion();
    }
}

#else

VOID
Std::Mutex::Lock(
    VOID
    ) noexcept
{
    AcquireSRWLockExclusive( &NativeLock );
}

bool
Std::Mutex::TryLock(
    VOID
    ) noexcept
{
    return TryAcquireSRWLockExclusive( &NativeLock ) != FALSE;
}

VOID
Std::Mutex::Unlock(
    VOID
    ) noexcept
{
    ReleaseSRWLockExclusive( &NativeLock );
}

#endif

Std::Mutex::NativeHandleType
Std::Mutex::NativeHandle(
    VOID
    ) noexcept
{
    return &NativeLock;
}
