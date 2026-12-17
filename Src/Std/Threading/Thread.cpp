#include "Std/Threading/Thread.h"

Std::Thread::Thread(
    _Inout_ Thread&& Other
    ) noexcept :
    Handle( Exchange( Other.Handle, nullptr ) ),
    Identifier( Exchange( Other.Identifier, 0UL ) )
{
}

Std::Thread::~Thread(
    VOID
    )
{
    Join();
}

Std::Thread&
Std::Thread::operator=(
    _Inout_ Thread&& Other
    ) noexcept
{
    if ( this != &Other )
    {
        Join();

        Handle     = Exchange( Other.Handle, nullptr );
        Identifier = Exchange( Other.Identifier, 0UL );
    }

    return *this;
}

bool
Std::Thread::Join(
    VOID
    ) noexcept
{
    if ( Handle == nullptr )
    {
        return false;
    }

    if ( Identifier == ThisThread::GetId() )
    {
        Detach();
        return false;
    }

#if defined( CRT_KERNEL_MODE )
    if ( KeGetCurrentIrql() != PASSIVE_LEVEL )
    {
        return false;
    }

    ZwWaitForSingleObject( Handle, FALSE, nullptr );
    ZwClose( Handle );
#else
    WaitForSingleObject( Handle, INFINITE );
    CloseHandle( Handle );
#endif

    Handle     = nullptr;
    Identifier = 0;

    return true;
}

VOID
Std::Thread::Detach(
    VOID
    ) noexcept
{
    if ( Handle != nullptr )
    {
#if defined( CRT_KERNEL_MODE )
        if ( KeGetCurrentIrql() == PASSIVE_LEVEL )
        {
            ZwClose( Handle );
        }
#else
        CloseHandle( Handle );
#endif
    }

    Handle     = nullptr;
    Identifier = 0;
}

bool
Std::Thread::IsJoinable(
    VOID
    ) const noexcept
{
    return Handle != nullptr;
}

ULONG
Std::Thread::GetId(
    VOID
    ) const noexcept
{
    return Identifier;
}

HANDLE
Std::Thread::NativeHandle(
    VOID
    ) const noexcept
{
    return Handle;
}

ULONG
Std::Thread::HardwareConcurrency(
    VOID
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    return KeQueryActiveProcessorCountEx( ALL_PROCESSOR_GROUPS );
#else
    return GetActiveProcessorCount( ALL_PROCESSOR_GROUPS );
#endif
}

bool
Std::Thread::Launch(
    _In_ Internal::ThreadRoutine Routine,
    _In_ PVOID Context
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    OBJECT_ATTRIBUTES Attributes;
    HANDLE            ThreadHandle = nullptr;
    PVOID             ThreadObject = nullptr;

    InitializeObjectAttributes( &Attributes, nullptr, OBJ_KERNEL_HANDLE, nullptr, nullptr );

    if ( KeGetCurrentIrql() != PASSIVE_LEVEL )
    {
        return false;
    }

    if ( !NT_SUCCESS(
             PsCreateSystemThread( &ThreadHandle, THREAD_ALL_ACCESS, &Attributes, nullptr, nullptr, Routine, Context )
         ) )
    {
        return false;
    }

    Handle     = ThreadHandle;
    Identifier = 0;

    if ( NT_SUCCESS( ObReferenceObjectByHandle( ThreadHandle, 0, *PsThreadType, KernelMode, &ThreadObject, nullptr ) ) )
    {
        Identifier = HandleToULong( PsGetThreadId( static_cast< PETHREAD >( ThreadObject ) ) );

        ObDereferenceObject( ThreadObject );
    }

    return true;
#else
    ULONG  ThreadId  = 0;
    HANDLE NewThread = CreateThread( nullptr, 0, Routine, Context, 0, &ThreadId );

    if ( NewThread == nullptr )
    {
        return false;
    }

    Handle     = NewThread;
    Identifier = ThreadId;

    return true;
#endif
}

ULONG
Std::ThisThread::GetId(
    VOID
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    return HandleToULong( PsGetCurrentThreadId() );
#else
    return GetCurrentThreadId();
#endif
}

VOID
Std::ThisThread::YieldExecution(
    VOID
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    LARGE_INTEGER Interval;

    Interval.QuadPart = 0;

    if ( KeGetCurrentIrql() > APC_LEVEL )
    {
        return;
    }

    KeDelayExecutionThread( KernelMode, FALSE, &Interval );
#else
    SwitchToThread();
#endif
}

VOID
Std::ThisThread::Sleep(
    _In_ ULONG Milliseconds
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    LARGE_INTEGER Interval;

    Interval.QuadPart = -10000LL * static_cast< LONG64 >( Milliseconds );

    if ( KeGetCurrentIrql() > APC_LEVEL )
    {
        return;
    }

    KeDelayExecutionThread( KernelMode, FALSE, &Interval );
#else
    ::Sleep( Milliseconds );
#endif
}
