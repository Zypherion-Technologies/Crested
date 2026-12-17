#include "Crt/Memory/Heap.h"
#include "Crt/Memory/Memory.h"

#if defined( CRT_KERNEL_MODE )

static PVOID
AllocatePool(
    _In_ SIZE_T Size
    )
{
    if ( Size > MAXSIZE_T - sizeof( Crt::PoolHeader ) || KeGetCurrentIrql() > DISPATCH_LEVEL )
    {
        return nullptr;
    }

    Crt::PoolHeader* Header = static_cast< Crt::PoolHeader* >(
        ExAllocatePool2( POOL_FLAG_NON_PAGED, Size + sizeof( Crt::PoolHeader ), Crt::PoolTag )
    );

    if ( Header == nullptr )
    {
        return nullptr;
    }

    Header->Size = Size;

    return Header + 1;
}

static Crt::PoolHeader*
GetPoolHeader(
    _In_ PVOID Memory
    )
{
    return static_cast< Crt::PoolHeader* >( Memory ) - 1;
}

#endif

CRT_ALLOCATOR
CRT_NO_ALIAS
CRT_RESTRICT
PVOID
__cdecl
malloc(
    _In_ size_t Size
    )
{
#if defined( CRT_KERNEL_MODE )
    return AllocatePool( Size );
#else
    return HeapAlloc( GetProcessHeap(), 0, Size );
#endif
}

CRT_ALLOCATOR
CRT_NO_ALIAS
CRT_RESTRICT
PVOID
__cdecl
calloc(
    _In_ size_t Count,
    _In_ size_t Size
    )
{
    if ( Size != 0 && Count > MAXSIZE_T / Size )
    {
        return nullptr;
    }

#if defined( CRT_KERNEL_MODE )
    return AllocatePool( Count * Size );
#else
    return HeapAlloc( GetProcessHeap(), HEAP_ZERO_MEMORY, Count * Size );
#endif
}

CRT_ALLOCATOR
CRT_NO_ALIAS
CRT_RESTRICT
PVOID
__cdecl
realloc(
    _Pre_maybenull_ _Post_invalid_ PVOID Memory,
    _In_ size_t Size
    )
{
    if ( Memory == nullptr )
    {
        return malloc( Size );
    }

    if ( Size == 0 )
    {
        free( Memory );
        return nullptr;
    }

#if defined( CRT_KERNEL_MODE )
    const SIZE_T OldSize     = GetPoolHeader( Memory )->Size;
    PVOID        Replacement = AllocatePool( Size );

    if ( Replacement == nullptr )
    {
        return nullptr;
    }

    memcpy( Replacement, Memory, OldSize < Size ? OldSize : Size );
    free( Memory );

    return Replacement;
#else
    return HeapReAlloc( GetProcessHeap(), 0, Memory, Size );
#endif
}

CRT_NO_ALIAS
VOID
__cdecl
free(
    _Pre_maybenull_ _Post_invalid_ PVOID Memory
    )
{
    if ( Memory == nullptr )
    {
        return;
    }

#if defined( CRT_KERNEL_MODE )
    if ( KeGetCurrentIrql() > DISPATCH_LEVEL )
    {
        return;
    }

    ExFreePoolWithTag( GetPoolHeader( Memory ), Crt::PoolTag );
#else
    HeapFree( GetProcessHeap(), 0, Memory );
#endif
}
