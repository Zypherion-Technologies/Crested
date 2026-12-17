#pragma once

#include "Crt/Core/Platform.h"

extern "C"
{
    size_t
    __cdecl
    strlen(
        _In_z_ PCSTR String
        );

    size_t
    __cdecl
    strnlen(
        _In_reads_or_z_( MaximumCount ) PCSTR String,
        _In_ size_t MaximumCount
        );

    INT
    __cdecl
    strcmp(
        _In_z_ PCSTR Left,
        _In_z_ PCSTR Right
        );

    INT
    __cdecl
    strncmp(
        _In_reads_or_z_( MaximumCount ) PCSTR Left,
        _In_reads_or_z_( MaximumCount ) PCSTR Right,
        _In_ size_t MaximumCount
        );

    _CONST_RETURN CHAR*
    __cdecl
    strchr(
        _In_z_ PCSTR String,
        _In_ INT Character
        );

    _CONST_RETURN CHAR*
    __cdecl
    strrchr(
        _In_z_ PCSTR String,
        _In_ INT Character
        );

    _CONST_RETURN CHAR*
    __cdecl
    strstr(
        _In_z_ PCSTR String,
        _In_z_ PCSTR Substring
        );

    size_t
    __cdecl
    wcslen(
        _In_z_ PCWSTR String
        );

    size_t
    __cdecl
    wcsnlen(
        _In_reads_or_z_( MaximumCount ) PCWSTR String,
        _In_ size_t MaximumCount
        );

    INT
    __cdecl
    wcscmp(
        _In_z_ PCWSTR Left,
        _In_z_ PCWSTR Right
        );

    INT
    __cdecl
    wcsncmp(
        _In_reads_or_z_( MaximumCount ) PCWSTR Left,
        _In_reads_or_z_( MaximumCount ) PCWSTR Right,
        _In_ size_t MaximumCount
        );

    _CONST_RETURN WCHAR*
    __cdecl
    wcschr(
        _In_z_ PCWSTR String,
        _In_ WCHAR Character
        );

    _CONST_RETURN WCHAR*
    __cdecl
    wcsrchr(
        _In_z_ PCWSTR String,
        _In_ WCHAR Character
        );

    _CONST_RETURN WCHAR*
    __cdecl
    wcsstr(
        _In_z_ PCWSTR String,
        _In_z_ PCWSTR Substring
        );

#if defined( CRT_ABI_MSVC )
    CHAR*
    __cdecl
    strcpy(
        _Out_writes_z_( _String_length_( Source ) + 1 ) PSTR Destination,
        _In_z_ PCSTR Source
        );

    CHAR*
    __cdecl
    strncpy(
        _Out_writes_( Count ) PSTR Destination,
        _In_reads_or_z_( Count ) PCSTR Source,
        _In_ size_t Count
        );

    CHAR*
    __cdecl
    strcat(
        _Inout_z_ PSTR Destination,
        _In_z_ PCSTR Source
        );

    CHAR*
    __cdecl
    strncat(
        _Inout_z_ PSTR Destination,
        _In_reads_or_z_( Count ) PCSTR Source,
        _In_ size_t Count
        );

    size_t
    __cdecl
    strspn(
        _In_z_ PCSTR String,
        _In_z_ PCSTR Control
        );

    size_t
    __cdecl
    strcspn(
        _In_z_ PCSTR String,
        _In_z_ PCSTR Control
        );

    _CONST_RETURN CHAR*
    __cdecl
    strpbrk(
        _In_z_ PCSTR String,
        _In_z_ PCSTR Control
        );

    INT
    __cdecl
    strcpy_s(
        _Out_writes_z_( Size ) PSTR Destination,
        _In_ size_t Size,
        _In_z_ PCSTR Source
        );

    INT
    __cdecl
    strcat_s(
        _Inout_updates_z_( Size ) PSTR Destination,
        _In_ size_t Size,
        _In_z_ PCSTR Source
        );

    INT
    __cdecl
    strncpy_s(
        _Out_writes_z_( Size ) PSTR Destination,
        _In_ size_t Size,
        _In_reads_or_z_( Count ) PCSTR Source,
        _In_ size_t Count
        );

    INT
    __cdecl
    strncat_s(
        _Inout_updates_z_( Size ) PSTR Destination,
        _In_ size_t Size,
        _In_reads_or_z_( Count ) PCSTR Source,
        _In_ size_t Count
        );

    CHAR*
    __cdecl
    strtok_s(
        _Inout_opt_z_ PSTR String,
        _In_z_ PCSTR Delimiters,
        _Inout_ CHAR** Context
        );

    WCHAR*
    __cdecl
    wcscpy(
        _Out_writes_z_( _String_length_( Source ) + 1 ) PWSTR Destination,
        _In_z_ PCWSTR Source
        );

    WCHAR*
    __cdecl
    wcsncpy(
        _Out_writes_( Count ) PWSTR Destination,
        _In_reads_or_z_( Count ) PCWSTR Source,
        _In_ size_t Count
        );

    WCHAR*
    __cdecl
    wcscat(
        _Inout_z_ PWSTR Destination,
        _In_z_ PCWSTR Source
        );

    WCHAR*
    __cdecl
    wcsncat(
        _Inout_z_ PWSTR Destination,
        _In_reads_or_z_( Count ) PCWSTR Source,
        _In_ size_t Count
        );

    size_t
    __cdecl
    wcsspn(
        _In_z_ PCWSTR String,
        _In_z_ PCWSTR Control
        );

    size_t
    __cdecl
    wcscspn(
        _In_z_ PCWSTR String,
        _In_z_ PCWSTR Control
        );

    _CONST_RETURN WCHAR*
    __cdecl
    wcspbrk(
        _In_z_ PCWSTR String,
        _In_z_ PCWSTR Control
        );

    INT
    __cdecl
    wcscpy_s(
        _Out_writes_z_( Size ) PWSTR Destination,
        _In_ size_t Size,
        _In_z_ PCWSTR Source
        );

    INT
    __cdecl
    wcscat_s(
        _Inout_updates_z_( Size ) PWSTR Destination,
        _In_ size_t Size,
        _In_z_ PCWSTR Source
        );

    INT
    __cdecl
    wcsncpy_s(
        _Out_writes_z_( Size ) PWSTR Destination,
        _In_ size_t Size,
        _In_reads_or_z_( Count ) PCWSTR Source,
        _In_ size_t Count
        );

    INT
    __cdecl
    wcsncat_s(
        _Inout_updates_z_( Size ) PWSTR Destination,
        _In_ size_t Size,
        _In_reads_or_z_( Count ) PCWSTR Source,
        _In_ size_t Count
        );

    WCHAR*
    __cdecl
    wcstok_s(
        _Inout_opt_z_ PWSTR String,
        _In_z_ PCWSTR Delimiters,
        _Inout_ WCHAR** Context
        );

    INT
    __cdecl
    _stricmp(
        _In_z_ PCSTR Left,
        _In_z_ PCSTR Right
        );

    INT
    __cdecl
    _strnicmp(
        _In_reads_or_z_( Count ) PCSTR Left,
        _In_reads_or_z_( Count ) PCSTR Right,
        _In_ size_t Count
        );

    INT
    __cdecl
    _wcsicmp(
        _In_z_ PCWSTR Left,
        _In_z_ PCWSTR Right
        );

    INT
    __cdecl
    _wcsnicmp(
        _In_reads_or_z_( Count ) PCWSTR Left,
        _In_reads_or_z_( Count ) PCWSTR Right,
        _In_ size_t Count
        );

#if defined( CRT_USER_MODE )
    CHAR*
    __cdecl
    strtok(
        _Inout_opt_z_ PSTR String,
        _In_z_ PCSTR Delimiters
        );
#endif

#if defined( CRT_USER_MODE )
    WCHAR*
    __cdecl
    wcstok(
        _Inout_opt_z_ PWSTR String,
        _In_z_ PCWSTR Delimiters,
        _Inout_ WCHAR** Context
        );
#endif

    _Check_return_ _Ret_maybenull_ CHAR*
    __cdecl
    _strdup(
        _In_opt_z_ PCSTR String
        );

    _Check_return_ _Ret_maybenull_ WCHAR*
    __cdecl
    _wcsdup(
        _In_opt_z_ PCWSTR String
        );

    _Check_return_ _Ret_maybenull_ CHAR*
    __cdecl
    strdup(
        _In_opt_z_ PCSTR String
        );

    _Check_return_ _Ret_maybenull_ WCHAR*
    __cdecl
    wcsdup(
        _In_opt_z_ PCWSTR String
        );

    CHAR*
    __cdecl
    strtok_r(
        _Inout_opt_z_ PSTR String,
        _In_z_ PCSTR Delimiters,
        _Inout_ CHAR** Context
        );
#endif
}

namespace Crt
{
    constexpr INT TruncatedResult = 80;
    constexpr SIZE_T Truncate     = static_cast< SIZE_T >( -1 );
}

namespace Crt::Internal
{
    template< typename CharType >
    struct UnsignedCharacter
    {
        using Type = UCHAR;
    };

    template<>
    struct UnsignedCharacter< WCHAR >
    {
        using Type = WCHAR;
    };

    template< typename CharType >
    using MakeUnsignedCharacter = typename UnsignedCharacter< CharType >::Type;

    template< typename CharType >
    struct CharacterSet
    {
        ULONG64         Bits[ 4 ];
        const CharType* Wide;
    };
}
