#pragma once

#include "Crt/Core/Platform.h"

#if defined( CRT_KERNEL_MODE )

namespace Crt
{
    inline constexpr ULONG PoolTag = 'tsuC';

    struct PoolHeader
    {
        SIZE_T Size;
        SIZE_T Reserved;
    };

    static_assert( sizeof( PoolHeader ) == MEMORY_ALLOCATION_ALIGNMENT );
}

#endif

extern "C"
{
    _Check_return_
    _Ret_maybenull_
    _Post_writable_byte_size_( Size )
    CRT_ALLOCATOR
    CRT_NO_ALIAS
    CRT_RESTRICT
    PVOID
    __cdecl
    malloc(
        _In_ size_t Size
        );

    _Check_return_
    _Ret_maybenull_
    _Post_writable_byte_size_( Count * Size )
    CRT_ALLOCATOR
    CRT_NO_ALIAS
    CRT_RESTRICT
    PVOID
    __cdecl
    calloc(
        _In_ size_t Count,
        _In_ size_t Size
        );

    _Success_( return != nullptr )
    _Check_return_
    _Ret_maybenull_
    _Post_writable_byte_size_( Size )
    CRT_ALLOCATOR
    CRT_NO_ALIAS
    CRT_RESTRICT
    PVOID
    __cdecl
    realloc(
        _Pre_maybenull_ _Post_invalid_ PVOID Memory,
        _In_ size_t Size
        );

    CRT_NO_ALIAS
    VOID
    __cdecl
    free(
        _Pre_maybenull_ _Post_invalid_ PVOID Memory
        );
}
