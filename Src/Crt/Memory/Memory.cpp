#include "Crt/Memory/Memory.h"
#include "Crt/Memory/Simd.h"

#if defined( CRT_COMPILER_MSVC )
#pragma function( memcpy, memmove, memset, memcmp, memchr )
#endif

CRT_NO_BUILTIN
PVOID
__cdecl
memcpy(
    _Out_writes_bytes_all_( Size ) PVOID Destination,
    _In_reads_bytes_( Size ) const VOID* Source,
    _In_ size_t Size
    )
{
    return CrtMoveBytes( Destination, Source, Size );
}

CRT_NO_BUILTIN
PVOID
__cdecl
memmove(
    _Out_writes_bytes_all_( Size ) PVOID Destination,
    _In_reads_bytes_( Size ) const VOID* Source,
    _In_ size_t Size
    )
{
    return CrtMoveBytes( Destination, Source, Size );
}

CRT_NO_BUILTIN
PVOID
__cdecl
memset(
    _Out_writes_bytes_all_( Size ) PVOID Destination,
    _In_ INT Value,
    _In_ size_t Size
    )
{
    return CrtFillBytes( Destination, Value, Size );
}

CRT_NO_BUILTIN
INT
__cdecl
memcmp(
    _In_reads_bytes_( Size ) const VOID* Left,
    _In_reads_bytes_( Size ) const VOID* Right,
    _In_ size_t Size
    )
{
    return CrtCompareBytes( Left, Right, Size );
}

CRT_NO_BUILTIN
_CONST_RETURN VOID*
__cdecl
memchr(
    _In_reads_bytes_opt_( Size ) const VOID* Buffer,
    _In_ INT Value,
    _In_ size_t Size
    )
{
    const UCHAR* Bytes = static_cast< const UCHAR* >( Buffer );
    const SIZE_T Index = CrtFindByte( Bytes, static_cast< UCHAR >( Value ), Size );

    return Index < Size ? const_cast< UCHAR* >( Bytes + Index ) : nullptr;
}
