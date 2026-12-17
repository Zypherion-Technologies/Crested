#pragma once

#include "Crt/Core/Platform.h"

namespace Crt
{
    enum class FormatLength : UCHAR
    {
        Default,
        Char,
        Short,
        Long,
        LongLong,
        Size
    };

    struct FormatSpecification
    {
        BOOLEAN      LeftAlign;
        BOOLEAN      ZeroPad;
        BOOLEAN      ForceSign;
        BOOLEAN      SpaceSign;
        BOOLEAN      Alternate;
        INT          Width;
        INT          Precision;
        FormatLength Length;
        CHAR         Conversion;
    };

    SIZE_T
    FormatStringV(
        _Out_writes_opt_( BufferSize ) PSTR Buffer,
        _In_ SIZE_T BufferSize,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    SIZE_T
    __cdecl
    FormatString(
        _Out_writes_opt_( BufferSize ) PSTR Buffer,
        _In_ SIZE_T BufferSize,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );

    SIZE_T
    FormatWideStringV(
        _Out_writes_opt_( BufferSize ) PWSTR Buffer,
        _In_ SIZE_T BufferSize,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        );

    SIZE_T
    __cdecl
    FormatWideString(
        _Out_writes_opt_( BufferSize ) PWSTR Buffer,
        _In_ SIZE_T BufferSize,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        );
}

namespace Crt::Internal
{
    template< typename CharType >
    struct FormatSink
    {
        CharType* Buffer;
        SIZE_T    Capacity;
        SIZE_T    Length;
    };

    inline constexpr ULONG FormatIsoWide = 0x1;

    SIZE_T
    FormatCharacters(
        _Out_writes_opt_( Capacity ) PSTR Buffer,
        _In_ SIZE_T Capacity,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments,
        _In_ ULONG Options
        ) noexcept;

    SIZE_T
    FormatCharacters(
        _Out_writes_opt_( Capacity ) PWSTR Buffer,
        _In_ SIZE_T Capacity,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments,
        _In_ ULONG Options
        ) noexcept;

    ULONG
    DecodeUtf8(
        _Inout_ PCSTR* Cursor
        ) noexcept;

    SIZE_T
    EncodeUtf8(
        _In_ ULONG CodePoint,
        _Out_writes_( 4 ) PSTR Units
        ) noexcept;

    ULONG
    DecodeUtf16(
        _Inout_ PCWSTR* Cursor
        ) noexcept;

    SIZE_T
    EncodeUtf16(
        _In_ ULONG CodePoint,
        _Out_writes_( 2 ) PWSTR Units
        ) noexcept;
}
