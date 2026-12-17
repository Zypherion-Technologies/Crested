#pragma once

#include "Crt/Core/Platform.h"

extern "C"
{
    double
    __cdecl
    strtod(
        _In_z_ PCSTR String,
        _Out_opt_ PSTR* End
        );

    float
    __cdecl
    strtof(
        _In_z_ PCSTR String,
        _Out_opt_ PSTR* End
        );

    double
    __cdecl
    atof(
        _In_z_ PCSTR String
        );

    double
    __cdecl
    wcstod(
        _In_z_ PCWSTR String,
        _Out_opt_ PWSTR* End
        );

    float
    __cdecl
    wcstof(
        _In_z_ PCWSTR String,
        _Out_opt_ PWSTR* End
        );

#if defined( CRT_ABI_MSVC )
    double
    __cdecl
    _wtof(
        _In_z_ PCWSTR String
        );
#endif

    LONG
    __cdecl
    strtol(
        _In_z_ PCSTR String,
        _Out_opt_ PSTR* End,
        _In_ INT Base
        );

    ULONG
    __cdecl
    strtoul(
        _In_z_ PCSTR String,
        _Out_opt_ PSTR* End,
        _In_ INT Base
        );

    LONG64
    __cdecl
    strtoll(
        _In_z_ PCSTR String,
        _Out_opt_ PSTR* End,
        _In_ INT Base
        );

    ULONG64
    __cdecl
    strtoull(
        _In_z_ PCSTR String,
        _Out_opt_ PSTR* End,
        _In_ INT Base
        );

#if defined( CRT_ABI_MSVC )
    LONG64
    __cdecl
    _strtoi64(
        _In_z_ PCSTR String,
        _Out_opt_ PSTR* End,
        _In_ INT Base
        );

    ULONG64
    __cdecl
    _strtoui64(
        _In_z_ PCSTR String,
        _Out_opt_ PSTR* End,
        _In_ INT Base
        );
#endif

    LONG
    __cdecl
    wcstol(
        _In_z_ PCWSTR String,
        _Out_opt_ PWSTR* End,
        _In_ INT Base
        );

    ULONG
    __cdecl
    wcstoul(
        _In_z_ PCWSTR String,
        _Out_opt_ PWSTR* End,
        _In_ INT Base
        );

    LONG64
    __cdecl
    wcstoll(
        _In_z_ PCWSTR String,
        _Out_opt_ PWSTR* End,
        _In_ INT Base
        );

    ULONG64
    __cdecl
    wcstoull(
        _In_z_ PCWSTR String,
        _Out_opt_ PWSTR* End,
        _In_ INT Base
        );

#if defined( CRT_ABI_MSVC )
    LONG64
    __cdecl
    _wcstoi64(
        _In_z_ PCWSTR String,
        _Out_opt_ PWSTR* End,
        _In_ INT Base
        );

    ULONG64
    __cdecl
    _wcstoui64(
        _In_z_ PCWSTR String,
        _Out_opt_ PWSTR* End,
        _In_ INT Base
        );
#endif

    INT
    __cdecl
    atoi(
        _In_z_ PCSTR String
        );

    LONG
    __cdecl
    atol(
        _In_z_ PCSTR String
        );

    LONG64
    __cdecl
    atoll(
        _In_z_ PCSTR String
        );

#if defined( CRT_ABI_MSVC )
    LONG64
    __cdecl
    _atoi64(
        _In_z_ PCSTR String
        );

    INT
    __cdecl
    _wtoi(
        _In_z_ PCWSTR String
        );

    LONG
    __cdecl
    _wtol(
        _In_z_ PCWSTR String
        );

    LONG64
    __cdecl
    _wtoll(
        _In_z_ PCWSTR String
        );

    LONG64
    __cdecl
    _wtoi64(
        _In_z_ PCWSTR String
        );
#endif
}
