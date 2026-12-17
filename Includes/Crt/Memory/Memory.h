#pragma once

#include "Crt/Core/Platform.h"

extern "C"
{
    PVOID
    __cdecl
    memcpy(
        _Out_writes_bytes_all_( Size ) PVOID Destination,
        _In_reads_bytes_( Size ) const VOID* Source,
        _In_ size_t Size
        );

    PVOID
    __cdecl
    memmove(
        _Out_writes_bytes_all_( Size ) PVOID Destination,
        _In_reads_bytes_( Size ) const VOID* Source,
        _In_ size_t Size
        );

    PVOID
    __cdecl
    memset(
        _Out_writes_bytes_all_( Size ) PVOID Destination,
        _In_ INT Value,
        _In_ size_t Size
        );

    INT
    __cdecl
    memcmp(
        _In_reads_bytes_( Size ) const VOID* Left,
        _In_reads_bytes_( Size ) const VOID* Right,
        _In_ size_t Size
        );

    _CONST_RETURN VOID*
    __cdecl
    memchr(
        _In_reads_bytes_opt_( Size ) const VOID* Buffer,
        _In_ INT Value,
        _In_ size_t Size
        );
}
