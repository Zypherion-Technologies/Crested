#pragma once

#include "Crt/Core/Platform.h"

extern "C"
{
    typedef INT( __cdecl* CrtCompareRoutine )( const VOID* Left, const VOID* Right );
    typedef INT( __cdecl* CrtCompareContextRoutine )( PVOID Context, const VOID* Left, const VOID* Right );

#if defined( CRT_ABI_MSVC )
    VOID
    __cdecl
    qsort(
        _Inout_updates_bytes_( Count* Size ) PVOID Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareRoutine Compare
        );

    VOID
    __cdecl
    qsort_s(
        _Inout_updates_bytes_( Count* Size ) PVOID Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareContextRoutine Compare,
        _In_opt_ PVOID Context
        );

    _Check_return_ PVOID
    __cdecl
    bsearch(
        _In_ const VOID* Key,
        _In_reads_bytes_( Count * Size ) const VOID* Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareRoutine Compare
        );

    _Check_return_ PVOID
    __cdecl
    bsearch_s(
        _In_ const VOID* Key,
        _In_reads_bytes_( Count * Size ) const VOID* Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareContextRoutine Compare,
        _In_opt_ PVOID Context
        );
#endif
}
