#include "Crt/Text/String.h"
#include "Crt/Memory/Simd.h"

#if defined( CRT_COMPILER_MSVC )
#pragma function( strlen, strcmp, strncmp, wcslen, wcscmp, wcsncmp )
#endif

CRT_NO_BUILTIN
size_t
__cdecl
strlen(
    _In_z_ PCSTR String
    )
{
    return Crt::NarrowStringLength( String );
}

CRT_NO_BUILTIN
size_t
__cdecl
strnlen(
    _In_reads_or_z_( MaximumCount ) PCSTR String,
    _In_ size_t MaximumCount
    )
{
    return Crt::FindByte( reinterpret_cast< const UCHAR* >( String ), 0, MaximumCount );
}

CRT_NO_BUILTIN
INT
__cdecl
strcmp(
    _In_z_ PCSTR Left,
    _In_z_ PCSTR Right
    )
{
    return Crt::CompareNarrowStrings( Left, Right, static_cast< SIZE_T >( -1 ) );
}

CRT_NO_BUILTIN
INT
__cdecl
strncmp(
    _In_reads_or_z_( MaximumCount ) PCSTR Left,
    _In_reads_or_z_( MaximumCount ) PCSTR Right,
    _In_ size_t MaximumCount
    )
{
    return Crt::CompareNarrowStrings( Left, Right, MaximumCount );
}

CRT_NO_BUILTIN
_CONST_RETURN CHAR*
__cdecl
strchr(
    _In_z_ PCSTR String,
    _In_ INT Character
    )
{
    const CHAR Target = static_cast< CHAR >( Character );
    PCSTR      Found  = Crt::FindNarrowCharacterOrEnd( String, Target );

    return *Found == Target ? const_cast< CHAR* >( Found ) : nullptr;
}

CRT_NO_BUILTIN
_CONST_RETURN CHAR*
__cdecl
strrchr(
    _In_z_ PCSTR String,
    _In_ INT Character
    )
{
    const SIZE_T Count = Crt::NarrowStringLength( String ) + 1;
    const SIZE_T Index =
        Crt::FindLastByte( reinterpret_cast< const UCHAR* >( String ), static_cast< UCHAR >( Character ), Count );

    return Index < Count ? const_cast< CHAR* >( String + Index ) : nullptr;
}

CRT_NO_BUILTIN
_CONST_RETURN CHAR*
__cdecl
strstr(
    _In_z_ PCSTR String,
    _In_z_ PCSTR Substring
    )
{
    constexpr SIZE_T ChunkSize = 0x1000;

    const SIZE_T PatternLength = Crt::NarrowStringLength( Substring );

    if ( PatternLength == 0 )
    {
        return const_cast< CHAR* >( String );
    }

    for ( SIZE_T Position = 0;; Position += ChunkSize )
    {
        const SIZE_T Window    = ChunkSize + PatternLength - 1;
        const SIZE_T Available = Crt::FindByte( reinterpret_cast< const UCHAR* >( String + Position ), 0, Window );

        if ( Available < PatternLength )
        {
            return nullptr;
        }

        const SIZE_T Found = Crt::FindNarrowSubstring( String + Position, Available, Substring, PatternLength );

        if ( Found != Crt::SubstringNotFound )
        {
            return const_cast< CHAR* >( String + Position + Found );
        }

        if ( Available < Window )
        {
            return nullptr;
        }
    }
}

CRT_NO_BUILTIN
size_t
__cdecl
wcslen(
    _In_z_ PCWSTR String
    )
{
    return Crt::WideStringLength( String );
}

CRT_NO_BUILTIN
size_t
__cdecl
wcsnlen(
    _In_reads_or_z_( MaximumCount ) PCWSTR String,
    _In_ size_t MaximumCount
    )
{
    return Crt::FindWideCharacter( String, L'\0', MaximumCount );
}

CRT_NO_BUILTIN
INT
__cdecl
wcscmp(
    _In_z_ PCWSTR Left,
    _In_z_ PCWSTR Right
    )
{
    return Crt::CompareWideStrings( Left, Right, static_cast< SIZE_T >( -1 ) );
}

CRT_NO_BUILTIN
INT
__cdecl
wcsncmp(
    _In_reads_or_z_( MaximumCount ) PCWSTR Left,
    _In_reads_or_z_( MaximumCount ) PCWSTR Right,
    _In_ size_t MaximumCount
    )
{
    return Crt::CompareWideStrings( Left, Right, MaximumCount );
}

CRT_NO_BUILTIN
_CONST_RETURN WCHAR*
__cdecl
wcschr(
    _In_z_ PCWSTR String,
    _In_ WCHAR Character
    )
{
    PCWSTR Found = Crt::FindWideCharacterOrEnd( String, Character );

    return *Found == Character ? const_cast< WCHAR* >( Found ) : nullptr;
}

CRT_NO_BUILTIN
_CONST_RETURN WCHAR*
__cdecl
wcsrchr(
    _In_z_ PCWSTR String,
    _In_ WCHAR Character
    )
{
    const SIZE_T Count = Crt::WideStringLength( String ) + 1;
    const SIZE_T Index = Crt::FindLastWideCharacter( String, Character, Count );

    return Index < Count ? const_cast< WCHAR* >( String + Index ) : nullptr;
}

CRT_NO_BUILTIN
_CONST_RETURN WCHAR*
__cdecl
wcsstr(
    _In_z_ PCWSTR String,
    _In_z_ PCWSTR Substring
    )
{
    constexpr SIZE_T ChunkSize = 0x800;

    const SIZE_T PatternLength = Crt::WideStringLength( Substring );

    if ( PatternLength == 0 )
    {
        return const_cast< WCHAR* >( String );
    }

    for ( SIZE_T Position = 0;; Position += ChunkSize )
    {
        const SIZE_T Window    = ChunkSize + PatternLength - 1;
        const SIZE_T Available = Crt::FindWideCharacter( String + Position, L'\0', Window );

        if ( Available < PatternLength )
        {
            return nullptr;
        }

        const SIZE_T Found = Crt::FindWideSubstring( String + Position, Available, Substring, PatternLength );

        if ( Found != Crt::SubstringNotFound )
        {
            return const_cast< WCHAR* >( String + Position + Found );
        }

        if ( Available < Window )
        {
            return nullptr;
        }
    }
}
