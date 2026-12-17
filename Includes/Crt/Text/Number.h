#pragma once

#include "Crt/Core/Platform.h"

namespace Crt::Internal
{
    inline constexpr SIZE_T DecimalDigitCapacity = 800;
    inline constexpr ULONG  BigIntegerLimbCount  = 100;

    struct BigInteger
    {
        ULONG Count;
        ULONG Limbs[ BigIntegerLimbCount ];
    };

    SIZE_T
    ExactDecimal(
        _In_ double Value,
        _Out_writes_( DecimalDigitCapacity ) PSTR Digits,
        _Out_ INT& Exponent
        ) noexcept;

    SIZE_T
    ShortestDecimal(
        _In_ double Value,
        _Out_writes_( 17 ) PSTR Digits,
        _Out_ INT& Exponent
        ) noexcept;

    SIZE_T
    ShortestDecimal(
        _In_ float Value,
        _Out_writes_( 17 ) PSTR Digits,
        _Out_ INT& Exponent
        ) noexcept;

    SIZE_T
    RoundDecimal(
        _Inout_updates_( Count ) PSTR Digits,
        _In_ SIZE_T Count,
        _In_ LONG64 Keep,
        _Inout_ INT& Exponent
        ) noexcept;

    inline constexpr ULONG FloatAlternate   = 0x01;
    inline constexpr ULONG FloatForceSign   = 0x02;
    inline constexpr ULONG FloatSpaceSign   = 0x04;
    inline constexpr ULONG FloatShortest    = 0x08;
    inline constexpr ULONG FloatNoHexPrefix = 0x10;
    inline constexpr ULONG FloatSingle      = 0x20;

    struct FloatPiece
    {
        const CHAR* Text;
        SIZE_T      Length;
        CHAR        Fill;
    };

    struct BinaryFormat
    {
        ULONG SignificandBits;
        LONG  MaximumExponent;
        LONG  MaximumDecimalExponent;
        LONG  MinimumDecimalExponent;
    };

    struct DecimalNumber
    {
        UCHAR Digits[ DecimalDigitCapacity ];
        LONG  Count;
        LONG  Point;
        bool  Truncated;
    };

    struct FloatText
    {
        CHAR       Digits[ DecimalDigitCapacity + 2 ];
        CHAR       Sign;
        CHAR       Exponent[ 8 ];
        FloatPiece Pieces[ 12 ];
        ULONG      PieceCount;
        ULONG      PrefixCount;
        SIZE_T     Length;
        bool       Finite;
    };

    VOID
    FormatFloat(
        _In_ double Value,
        _In_ CHAR Conversion,
        _In_ INT Precision,
        _In_ ULONG Flags,
        _Out_ FloatText& Text
        ) noexcept;

    typedef VOID( __cdecl* FloatFormatRoutine )(
        _In_ ULONG64     Bits,
        _In_ CHAR        Conversion,
        _In_ INT         Precision,
        _In_ ULONG       Flags,
        _Out_ FloatText& Text
    );
}

extern "C"
{
    VOID
    __cdecl
    CrtFormatFloatBits(
        _In_ ULONG64 Bits,
        _In_ CHAR Conversion,
        _In_ INT Precision,
        _In_ ULONG Flags,
        _Out_ Crt::Internal::FloatText& Text
        );
}

namespace Crt
{
    inline constexpr ULONG ParseNoPlusSign    = 0x01;
    inline constexpr ULONG ParseNoHexadecimal = 0x02;
    inline constexpr ULONG ParseNoPrefix      = 0x04;
    inline constexpr ULONG ParseHexadecimal   = 0x08;
    inline constexpr ULONG ParseNoExponent    = 0x10;
    inline constexpr ULONG ParseNeedExponent  = 0x20;

    SIZE_T
    ParseDouble(
        _In_reads_( Length ) const CHAR* Text,
        _In_ SIZE_T Length,
        _Out_ double& Value,
        _Out_ bool& OutOfRange,
        _In_ ULONG Flags = 0
        ) noexcept;

    SIZE_T
    ParseDouble(
        _In_reads_( Length ) const WCHAR* Text,
        _In_ SIZE_T Length,
        _Out_ double& Value,
        _Out_ bool& OutOfRange,
        _In_ ULONG Flags = 0
        ) noexcept;

    SIZE_T
    ParseFloat(
        _In_reads_( Length ) const CHAR* Text,
        _In_ SIZE_T Length,
        _Out_ float& Value,
        _Out_ bool& OutOfRange,
        _In_ ULONG Flags = 0
        ) noexcept;

    SIZE_T
    ParseFloat(
        _In_reads_( Length ) const WCHAR* Text,
        _In_ SIZE_T Length,
        _Out_ float& Value,
        _Out_ bool& OutOfRange,
        _In_ ULONG Flags = 0
        ) noexcept;

    SIZE_T
    ParseInteger(
        _In_reads_( Length ) const CHAR* Text,
        _In_ SIZE_T Length,
        _In_ ULONG Base,
        _Out_ ULONG64& Magnitude,
        _Out_ bool& Negative,
        _Out_ bool& Overflow,
        _In_ ULONG Flags = 0
        ) noexcept;

    SIZE_T
    ParseInteger(
        _In_reads_( Length ) const WCHAR* Text,
        _In_ SIZE_T Length,
        _In_ ULONG Base,
        _Out_ ULONG64& Magnitude,
        _Out_ bool& Negative,
        _Out_ bool& Overflow,
        _In_ ULONG Flags = 0
        ) noexcept;
}
