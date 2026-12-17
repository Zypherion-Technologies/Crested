#include "Crt/Startup/ThreadLocal.h"
#include "Crt/Memory/Heap.h"
#include "Crt/Startup/Initializers.h"

#if defined( CRT_ABI_MSVC )

#pragma section( ".tls", long, read, write )
#pragma section( ".tls$ZZZ", long, read, write )
#pragma section( ".CRT$XLA", long, read )
#pragma section( ".CRT$XLC", long, read )
#pragma section( ".CRT$XLZ", long, read )
#pragma section( ".CRT$XDA", long, read )
#pragma section( ".CRT$XDZ", long, read )
#pragma section( ".rdata$T", long, read )

#if defined( CRT_ARCH_X86 )
#pragma comment( linker, "/include:__tls_used" )
#pragma comment( linker, "/include:_CrtThreadLocalCallbacks" )
#else
#pragma comment( linker, "/include:_tls_used" )
#pragma comment( linker, "/include:CrtThreadLocalCallbacks" )
#endif

static VOID
NTAPI
ThreadLocalCallback(
    _In_ PVOID Module,
    _In_ ULONG Reason,
    _In_opt_ PVOID Reserved
    );

extern "C"
{
    ULONG _tls_index = 0;

    __declspec( allocate( ".tls" ) ) CHAR                                 _tls_start                   = 0;
    __declspec( allocate( ".tls$ZZZ" ) ) CHAR                             _tls_end                     = 0;
    __declspec( allocate( ".CRT$XLA" ) ) extern const PIMAGE_TLS_CALLBACK CrtThreadLocalCallbacksBegin = nullptr;
    __declspec( allocate( ".CRT$XLC" ) ) extern const PIMAGE_TLS_CALLBACK CrtThreadLocalCallbacks = ThreadLocalCallback;
    __declspec( allocate( ".CRT$XLZ" ) ) extern const PIMAGE_TLS_CALLBACK CrtThreadLocalCallbacksEnd = nullptr;

    __declspec( allocate( ".CRT$XDA" ) ) extern const Crt::VoidFunction CrtThreadInitializersBegin = nullptr;
    __declspec( allocate( ".CRT$XDZ" ) ) extern const Crt::VoidFunction CrtThreadInitializersEnd   = nullptr;

    __declspec( allocate( ".rdata$T" ) ) extern const IMAGE_TLS_DIRECTORY _tls_used = {
        reinterpret_cast< ULONG_PTR >( &_tls_start ),
        reinterpret_cast< ULONG_PTR >( &_tls_end ),
        reinterpret_cast< ULONG_PTR >( &_tls_index ),
        reinterpret_cast< ULONG_PTR >( &CrtThreadLocalCallbacksBegin + 1 ),
        0,
        { 0 }
    };

    __declspec( thread ) bool __tls_guard = false;
}

#endif

#if defined( CRT_ABI_MSVC )

struct ThreadLocalDestructorBlock
{
    ThreadLocalDestructorBlock* Next;
    ULONG                       Count;
    Crt::VoidFunction           Functions[ 30 ];
};

static thread_local ThreadLocalDestructorBlock  FirstDestructorBlock;
static thread_local ThreadLocalDestructorBlock* CurrentDestructorBlock;

static VOID
RunThreadLocalInitializers(
    VOID
    )
{
    if ( __tls_guard )
    {
        return;
    }

    __tls_guard = true;

    for ( const Crt::VoidFunction* Entry = &CrtThreadInitializersBegin + 1; Entry < &CrtThreadInitializersEnd; Entry++ )
    {
        if ( *Entry != nullptr )
        {
            ( *Entry )();
        }
    }
}

VOID
Crt::RunThreadLocalDestructors(
    VOID
    )
{
    ThreadLocalDestructorBlock* Block = CurrentDestructorBlock;

    CurrentDestructorBlock = nullptr;

    while ( Block != nullptr )
    {
        while ( Block->Count != 0 )
        {
            Block->Count--;
            Block->Functions[ Block->Count ]();
        }

        ThreadLocalDestructorBlock* const Next = Block->Next;

        if ( Block != &FirstDestructorBlock )
        {
            free( Block );
        }

        Block = Next;
    }
}

static VOID
NTAPI
ThreadLocalCallback(
    _In_ PVOID Module,
    _In_ ULONG Reason,
    _In_opt_ PVOID Reserved
    )
{
    UNREFERENCED_PARAMETER( Module );
    UNREFERENCED_PARAMETER( Reserved );

    if ( Reason == DLL_THREAD_ATTACH )
    {
        RunThreadLocalInitializers();
    }
    else if ( Reason == DLL_THREAD_DETACH || Reason == DLL_PROCESS_DETACH )
    {
        Crt::RunThreadLocalDestructors();
    }
}

extern "C"
{
    VOID
    __cdecl
    __dyn_tls_on_demand_init(
        VOID
        ) noexcept
    {
        RunThreadLocalInitializers();
    }

    VOID
    NTAPI
    __dyn_tls_init(
        _In_ PVOID Module,
        _In_ ULONG Reason,
        _In_opt_ PVOID Reserved
        )
    {
        ThreadLocalCallback( Module, Reason, Reserved );
    }

    INT
    __cdecl
    __tlregdtor(
        _In_ Crt::VoidFunction Function
        )
    {
        ThreadLocalDestructorBlock* Block =
            CurrentDestructorBlock != nullptr ? CurrentDestructorBlock : &FirstDestructorBlock;

        if ( Block->Count == sizeof( Block->Functions ) / sizeof( Block->Functions[ 0 ] ) )
        {
            ThreadLocalDestructorBlock* const Next =
                static_cast< ThreadLocalDestructorBlock* >( calloc( 1, sizeof( ThreadLocalDestructorBlock ) ) );

            if ( Next == nullptr )
            {
                return -1;
            }

            Next->Next = Block;
            Block      = Next;
        }

        Block->Functions[ Block->Count++ ] = Function;
        CurrentDestructorBlock             = Block;

        return 0;
    }
}

#else

extern "C"
{
    ULONG _tls_index = 0;

    __attribute__( ( section( ".tls" ) ) ) PVOID                   _tls_start                   = nullptr;
    __attribute__( ( section( ".tls$ZZZ" ) ) ) PVOID               _tls_end                     = nullptr;
    __attribute__( ( section( ".CRT$XLA" ) ) ) PIMAGE_TLS_CALLBACK CrtThreadLocalCallbacksBegin = nullptr;
    __attribute__( ( section( ".CRT$XLZ" ) ) ) PIMAGE_TLS_CALLBACK CrtThreadLocalCallbacksEnd   = nullptr;

    extern const IMAGE_TLS_DIRECTORY _tls_used = {
        reinterpret_cast< ULONG_PTR >( &_tls_start ),
        reinterpret_cast< ULONG_PTR >( &_tls_end ),
        reinterpret_cast< ULONG_PTR >( &_tls_index ),
        reinterpret_cast< ULONG_PTR >( &CrtThreadLocalCallbacksBegin + 1 ),
        0,
        0
    };

    PVOID __dso_handle = &__dso_handle;
}

struct EmulatedThreadLocal
{
    SIZE_T      Size;
    SIZE_T      Alignment;
    PVOID       Index;
    const VOID* Template;
};

struct ThreadLocalDestructor
{
    VOID( __cdecl* Function )( PVOID );
    PVOID Argument;
};

struct ThreadLocalData
{
    SIZE_T                 SlotCount;
    PVOID*                 Slots;
    SIZE_T                 DestructorCount;
    SIZE_T                 DestructorCapacity;
    ThreadLocalDestructor* Destructors;
};

static volatile LONG StorageIndex = static_cast< LONG >( FLS_OUT_OF_INDEXES );
static volatile LONG LastSlot     = 0;

static VOID
RunDestructors(
    _Inout_ ThreadLocalData* Data
    )
{
    while ( Data->DestructorCount != 0 )
    {
        Data->DestructorCount--;

        const ThreadLocalDestructor Destructor = Data->Destructors[ Data->DestructorCount ];

        Destructor.Function( Destructor.Argument );
    }
}

static VOID
WINAPI
ReleaseThreadLocalData(
    _In_opt_ PVOID Value
    )
{
    ThreadLocalData* const Data = static_cast< ThreadLocalData* >( Value );

    if ( Data == nullptr )
    {
        return;
    }

    FlsSetValue( static_cast< DWORD >( StorageIndex ), Data );
    RunDestructors( Data );
    FlsSetValue( static_cast< DWORD >( StorageIndex ), nullptr );

    for ( SIZE_T Index = 0; Index < Data->SlotCount; Index++ )
    {
        if ( Data->Slots[ Index ] != nullptr )
        {
            free( static_cast< PVOID* >( Data->Slots[ Index ] )[ -1 ] );
        }
    }

    free( Data->Slots );
    free( Data->Destructors );
    free( Data );
}

static ThreadLocalData*
GetThreadLocalData(
    VOID
    )
{
    if ( StorageIndex == static_cast< LONG >( FLS_OUT_OF_INDEXES ) )
    {
        const DWORD Allocated = FlsAlloc( ReleaseThreadLocalData );

        if ( Allocated != FLS_OUT_OF_INDEXES && InterlockedCompareExchange(
                                                    &StorageIndex,
                                                    static_cast< LONG >( Allocated ),
                                                    static_cast< LONG >( FLS_OUT_OF_INDEXES )
                                                ) != static_cast< LONG >( FLS_OUT_OF_INDEXES ) )
        {
            FlsFree( Allocated );
        }
    }

    ThreadLocalData* Data = static_cast< ThreadLocalData* >( FlsGetValue( static_cast< DWORD >( StorageIndex ) ) );

    if ( Data == nullptr )
    {
        Data = static_cast< ThreadLocalData* >( calloc( 1, sizeof( ThreadLocalData ) ) );

        if ( Data == nullptr || FlsSetValue( static_cast< DWORD >( StorageIndex ), Data ) == FALSE )
        {
            CRT_FAST_FAIL( FAST_FAIL_FATAL_APP_EXIT );
        }
    }

    return Data;
}

VOID
Crt::RunThreadLocalDestructors(
    VOID
    )
{
    if ( StorageIndex == static_cast< LONG >( FLS_OUT_OF_INDEXES ) )
    {
        return;
    }

    ThreadLocalData* const Data =
        static_cast< ThreadLocalData* >( FlsGetValue( static_cast< DWORD >( StorageIndex ) ) );

    if ( Data != nullptr )
    {
        RunDestructors( Data );
    }
}

extern "C"
{
    PVOID
    __cdecl
    __emutls_get_address(
        _Inout_ EmulatedThreadLocal* Variable
        )
    {
        SIZE_T Slot =
            reinterpret_cast< SIZE_T >( InterlockedCompareExchangePointer( &Variable->Index, nullptr, nullptr ) );

        if ( Slot == 0 )
        {
            const SIZE_T Assigned = static_cast< SIZE_T >( InterlockedIncrement( &LastSlot ) );
            const PVOID  Previous =
                InterlockedCompareExchangePointer( &Variable->Index, reinterpret_cast< PVOID >( Assigned ), nullptr );

            Slot = Previous != nullptr ? reinterpret_cast< SIZE_T >( Previous ) : Assigned;
        }

        ThreadLocalData* const Data = GetThreadLocalData();

        if ( Slot > Data->SlotCount )
        {
            const SIZE_T Count = Slot + 32;
            PVOID* const Slots = static_cast< PVOID* >( realloc( Data->Slots, Count * sizeof( PVOID ) ) );

            if ( Slots == nullptr )
            {
                CRT_FAST_FAIL( FAST_FAIL_FATAL_APP_EXIT );
            }

            for ( SIZE_T Index = Data->SlotCount; Index < Count; Index++ )
            {
                Slots[ Index ] = nullptr;
            }

            Data->Slots     = Slots;
            Data->SlotCount = Count;
        }

        PVOID& Copy = Data->Slots[ Slot - 1 ];

        if ( Copy == nullptr )
        {
            const SIZE_T Alignment = Variable->Alignment > sizeof( PVOID ) ? Variable->Alignment : sizeof( PVOID );
            PUCHAR const Block = static_cast< PUCHAR >( malloc( Variable->Size + sizeof( PVOID ) + Alignment - 1 ) );

            if ( Block == nullptr )
            {
                CRT_FAST_FAIL( FAST_FAIL_FATAL_APP_EXIT );
            }

            const ULONG_PTR Address =
                ( reinterpret_cast< ULONG_PTR >( Block ) + sizeof( PVOID ) + Alignment - 1 ) & ~( Alignment - 1 );
            PUCHAR const Value = reinterpret_cast< PUCHAR >( Address );

            reinterpret_cast< PVOID* >( Value )[ -1 ] = Block;

            for ( SIZE_T Index = 0; Index < Variable->Size; Index++ )
            {
                Value[ Index ] =
                    Variable->Template != nullptr ? static_cast< const UCHAR* >( Variable->Template )[ Index ] : 0;
            }

            Copy = Value;
        }

        return Copy;
    }

    INT
    __cdecl
    __cxa_thread_atexit(
        _In_ VOID( __cdecl* Function )( PVOID ),
        _In_opt_ PVOID Argument,
        _In_opt_ PVOID Module
        )
    {
        UNREFERENCED_PARAMETER( Module );

        ThreadLocalData* const Data = GetThreadLocalData();

        if ( Data->DestructorCount == Data->DestructorCapacity )
        {
            const SIZE_T                 Capacity = Data->DestructorCapacity == 0 ? 16 : Data->DestructorCapacity * 2;
            ThreadLocalDestructor* const Destructors = static_cast< ThreadLocalDestructor* >(
                realloc( Data->Destructors, Capacity * sizeof( ThreadLocalDestructor ) )
            );

            if ( Destructors == nullptr )
            {
                return -1;
            }

            Data->Destructors        = Destructors;
            Data->DestructorCapacity = Capacity;
        }

        Data->Destructors[ Data->DestructorCount++ ] = { Function, Argument };

        return 0;
    }
}

#endif
