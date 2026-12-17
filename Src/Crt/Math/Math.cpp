#include "Crt/Math/Math.h"
#include "Crt/Core/Word.h"
#include "Crt/Text/NumberTables.h"

#if defined( CRT_COMPILER_MSVC )
#pragma fp_contract( off )
#elif defined( CRT_COMPILER_CLANG )
#pragma clang fp contract( off )
#endif

//
// FDLIBM
// Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
//
// Developed at SunPro, a Sun Microsystems, Inc. business.
// Permission to use, copy, modify, and distribute this
// software is freely granted, provided that this notice
// is preserved.
//
static constexpr ULONG64 SignMask     = 1ULL << 63;
static constexpr ULONG64 FractionMask = ( 1ULL << 52 ) - 1;
static constexpr ULONG64 QuietNan     = 0xFFF8000000000000ULL;
static constexpr ULONG64 Infinity     = 0x7FF0000000000000ULL;
static constexpr double  RoundShift   = 0x1.8p52;

static constexpr double S1 = -0x1.5555555555549p-3;
static constexpr double S2 = 0x1.111111110f8a6p-7;
static constexpr double S3 = -0x1.a01a019c161d5p-13;
static constexpr double S4 = 0x1.71de357b1fe7dp-19;
static constexpr double S5 = -0x1.ae5e68a2b9cebp-26;
static constexpr double S6 = 0x1.5d93a5acfd57cp-33;

static constexpr double C1 = 0x1.555555555554cp-5;
static constexpr double C2 = -0x1.6c16c16c15177p-10;
static constexpr double C3 = 0x1.a01a019cb1590p-16;
static constexpr double C4 = -0x1.27e4f809c52adp-22;
static constexpr double C5 = 0x1.1ee9ebdb4b1c4p-29;
static constexpr double C6 = -0x1.8fae9be8838d4p-37;

static constexpr double TangentCoefficients[] = {
    0x1.5555555555563p-2,
    0x1.111111110fe7ap-3,
    0x1.ba1ba1bb341fep-5,
    0x1.664f48406d637p-6,
    0x1.226e3e96e8493p-7,
    0x1.d6d22c9560328p-9,
    0x1.7dbc8fee08315p-10,
    0x1.344d8f2f26501p-11,
    0x1.026f71a8d1068p-12,
    0x1.47e88a03792a6p-14,
    0x1.2b80f32f0a7e9p-14,
    -0x1.375cbdb605373p-16,
    0x1.b2a7074bf7ad4p-16,
};

static constexpr double QuarterPi   = 0x1.921fb54442d18p-1;
static constexpr double QuarterPiLo = 0x1.1a62633145c07p-55;
static constexpr double HalfPiHi    = 0x1.921fb54442d18p+0;
static constexpr double HalfPiLo    = 0x1.1a62633145c07p-54;
static constexpr double Pi          = 0x1.921fb54442d18p+1;
static constexpr double PiLo        = 0x1.1a62633145c07p-53;

static constexpr double ArcTangentCoefficients[] = {
    0x1.555555555550dp-2,
    -0x1.999999998ebc4p-3,
    0x1.24924920083ffp-3,
    -0x1.c71c6fe231671p-4,
    0x1.745cdc54c206ep-4,
    -0x1.3b0f2af749a6dp-4,
    0x1.10d66a0d03d51p-4,
    -0x1.dde2d52defd9ap-5,
    0x1.97b4b24760debp-5,
    -0x1.2b4442c6a6c2fp-5,
    0x1.0ad3ae322da11p-6,
};

static constexpr double ArcTangentHigh[] = {
    0x1.dac670561bb4fp-2,
    0x1.921fb54442d18p-1,
    0x1.f730bd281f69bp-1,
    0x1.921fb54442d18p+0,
};

static constexpr double ArcTangentLow[] = {
    0x1.a2b7f222f65e2p-56,
    0x1.1a62633145c07p-55,
    0x1.007887af0cbbdp-56,
    0x1.1a62633145c07p-54,
};

static constexpr double PS0 = 0x1.5555555555555p-3;
static constexpr double PS1 = -0x1.4d61203eb6f7dp-2;
static constexpr double PS2 = 0x1.9c1550e884455p-3;
static constexpr double PS3 = -0x1.48228b5688f3bp-5;
static constexpr double PS4 = 0x1.9efe07501b288p-11;
static constexpr double PS5 = 0x1.23de10dfdf709p-15;
static constexpr double QS1 = -0x1.33a271c8a2d4bp+1;
static constexpr double QS2 = 0x1.02ae59c598ac8p+1;
static constexpr double QS3 = -0x1.6066c1b8d0159p-1;
static constexpr double QS4 = 0x1.3b8c5b12e9282p-4;

static constexpr double CubeP0 = 0x1.e03e60f61e692p+0;
static constexpr double CubeP1 = -0x1.e28e092f02420p+0;
static constexpr double CubeP2 = 0x1.9f1604a49d6c2p+0;
static constexpr double CubeP3 = -0x1.844cbbee751d9p-1;
static constexpr double CubeP4 = 0x1.2b000d4e4edd7p-3;

static double
AsDouble(
    _In_ ULONG64 Bits
    )
{
    return __builtin_bit_cast( double, Bits );
}

static ULONG64
AsBits(
    _In_ double Value
    )
{
    return __builtin_bit_cast( ULONG64, Value );
}

static ULONG
HighWord(
    _In_ double Value
    )
{
    return static_cast< ULONG >( AsBits( Value ) >> 32 );
}

static double
ClearLowWord(
    _In_ double Value
    )
{
    return AsDouble( AsBits( Value ) & 0xFFFFFFFF00000000ULL );
}

static double
TableValue(
    _In_ ULONG64 Bits
    )
{
    return AsDouble( Bits );
}

static double
PowerOfTwo(
    _In_ LONG Exponent
    )
{
    return AsDouble( static_cast< ULONG64 >( Exponent + 1023 ) << 52 );
}

static double
NearestInteger(
    _In_ double Value
    )
{
    return ( Value + RoundShift ) - RoundShift;
}

static double
SmallToDouble(
    _In_ ULONG64 Value
    )
{
    return static_cast< double >( static_cast< ULONG >( Value >> 32 ) ) * 4294967296.0 +
           static_cast< double >( static_cast< ULONG >( Value ) );
}

static double
SquareRoot(
    _In_ double Value
    )
{
#if defined( CRT_COMPILER_GNU_LIKE )
    double Result;

    __asm__( "sqrtsd %1, %0" : "=x"( Result ) : "x"( Value ) );

    return Result;
#else
    return CrtSquareRoot( Value );
#endif
}

static VOID
TwoSum(
    _In_ double Left,
    _In_ double Right,
    _Out_ double& Sum,
    _Out_ double& Error
    )
{
    Sum = Left + Right;

    const double Virtual = Sum - Left;

    Error = ( Left - ( Sum - Virtual ) ) + ( Right - Virtual );
}

static VOID
Split(
    _In_ double Value,
    _Out_ double& High,
    _Out_ double& Low
    )
{
    const double Scaled = 0x1.0000002p27 * Value;

    High = Scaled - ( Scaled - Value );
    Low  = Value - High;
}

static VOID
TwoProduct(
    _In_ double Left,
    _In_ double Right,
    _Out_ double& Product,
    _Out_ double& Error
    )
{
    double LeftHigh  = 0.0;
    double LeftLow   = 0.0;
    double RightHigh = 0.0;
    double RightLow  = 0.0;

    Product = Left * Right;
    Split( Left, LeftHigh, LeftLow );
    Split( Right, RightHigh, RightLow );
    Error = ( ( LeftHigh * RightHigh - Product ) + LeftHigh * RightLow + LeftLow * RightHigh ) + LeftLow * RightLow;
}

static double
ExpScaled(
    _In_ LONG K,
    _In_ double R,
    _In_ LONG Extra
    )
{
    const ULONG   Index    = static_cast< ULONG >( K ) & 127;
    const LONG    Exponent = ( K >> 7 ) + Extra;
    const ULONG64 Bits     = Crt::Tables::Exp[ Index ][ 1 ];
    const double  Square   = R * R;
    const double  Taylor =
        R + Square * ( 0.5 + R * ( 1.0 / 6 + R * ( 1.0 / 24 + R * ( 1.0 / 120 + R * ( 1.0 / 720 ) ) ) ) );
    const double Fraction = TableValue( Crt::Tables::Exp[ Index ][ 0 ] ) + Taylor;

    if ( Exponent >= -960 && Exponent <= 1022 )
    {
        const double Scale = AsDouble( Bits + ( static_cast< ULONG64 >( static_cast< LONG64 >( Exponent ) ) << 52 ) );

        return Scale + Scale * Fraction;
    }

    if ( Exponent > 1022 )
    {
        const double Scale =
            AsDouble( Bits + ( static_cast< ULONG64 >( static_cast< LONG64 >( Exponent - 1009 ) ) << 52 ) );

        return ( Scale + Scale * Fraction ) * 0x1p1009;
    }

    const double Scale =
        AsDouble( Bits + ( static_cast< ULONG64 >( static_cast< LONG64 >( Exponent + 1022 ) ) << 52 ) );
    double Result = Scale + Scale * Fraction;

    if ( Result < 1.0 )
    {
        double       Low  = Scale - Result + Scale * Fraction;
        const double High = 1.0 + Result;

        Low    = 1.0 - High + Result + Low;
        Result = ( High + Low ) - 1.0;
    }

    return Result * 0x1p-1022;
}

static double
ExpCore(
    _In_ double Value,
    _In_ double Tail,
    _In_ LONG Extra
    )
{
    if ( Value != Value )
    {
        return Value + Value;
    }

    if ( Value > 711.0 )
    {
        return AsDouble( Infinity );
    }

    if ( Value < -746.0 )
    {
        return 0.0;
    }

    const double Scaled  = TableValue( Crt::Tables::InverseLn2N ) * Value;
    const double Integer = NearestInteger( Scaled );
    const double R =
        ( Value - Integer * TableValue( Crt::Tables::Ln2NHigh ) ) - Integer * TableValue( Crt::Tables::Ln2NLow ) + Tail;

    return ExpScaled( static_cast< LONG >( Integer ), R, Extra );
}

static double
LogDoubleDouble(
    _In_ ULONG64 Bits,
    _In_ LONG Adjust,
    _Out_ double& Tail
    )
{
    const ULONG64  Offset  = Bits - Crt::Tables::LogOffset;
    const ULONG    Index   = static_cast< ULONG >( Offset >> ( 52 - Crt::Tables::LogTableBits ) ) & 127;
    const LONG     K       = static_cast< LONG >( static_cast< LONG64 >( Offset ) >> 52 ) + Adjust;
    const ULONG64  ZBits   = Bits - ( Offset & 0xFFF0000000000000ULL );
    const double   Z       = AsDouble( ZBits );
    const ULONG64* Entry   = Crt::Tables::Log[ Index ];
    const double   Inverse = TableValue( Entry[ 0 ] );
    const double   LogHigh = TableValue( Entry[ 1 ] );
    const double   LogLow  = TableValue( Entry[ 2 ] );
    const double   KDouble = static_cast< double >( K );
    const double   ZHigh   = AsDouble( ( ZBits + ( 1ULL << 31 ) ) & 0xFFFFFFFF00000000ULL );
    const double   ZLow    = Z - ZHigh;
    const double   RHigh   = ZHigh * Inverse - 1.0;
    const double   RLow    = ZLow * Inverse;
    const double   R       = RHigh + RLow;
    const double   T1      = KDouble * TableValue( Crt::Tables::Ln2High ) + LogHigh;
    double         T2      = 0.0;
    double         Low2    = 0.0;

    TwoSum( T1, R, T2, Low2 );

    const double Low1       = KDouble * TableValue( Crt::Tables::Ln2Low ) + LogLow;
    const double HalfR      = -0.5 * R;
    const double HalfRHigh  = -0.5 * RHigh;
    const double SquareHigh = RHigh * HalfRHigh;
    const double High       = T2 + SquareHigh;
    const double Low3       = RLow * ( HalfR + HalfRHigh );
    const double Low4       = T2 - High + SquareHigh;

    const double Square = R * R;
    const double Fourth = Square * Square;
    const double Series = Square *
                          R *
                          ( ( 1.0 / 3 - 0.25 * R ) +
                              Square * ( 0.2 - 1.0 / 6 * R ) +
                              Fourth * ( 1.0 / 7 - 0.125 * R ) +
                              Fourth * Square * ( ( 1.0 / 9 - 0.1 * R ) + Square * ( 1.0 / 11 ) ) );

    const double Low    = Low1 + Low2 + Low3 + Low4 + Series;
    const double Result = High + Low;

    Tail = High - Result + Low;

    return Result;
}

static double
LogFast(
    _In_ ULONG64 Bits,
    _In_ LONG Adjust,
    _Out_ double& Tail
    )
{
    const ULONG64  Offset  = Bits - Crt::Tables::LogOffset;
    const ULONG    Index   = static_cast< ULONG >( Offset >> ( 52 - Crt::Tables::LogTableBits ) ) & 127;
    const LONG     K       = static_cast< LONG >( static_cast< LONG64 >( Offset ) >> 52 ) + Adjust;
    const ULONG64  ZBits   = Bits - ( Offset & 0xFFF0000000000000ULL );
    const double   Z       = AsDouble( ZBits );
    const ULONG64* Entry   = Crt::Tables::Log[ Index ];
    const double   Inverse = TableValue( Entry[ 0 ] );
    const double   KDouble = static_cast< double >( K );
    const double   ZHigh   = AsDouble( ( ZBits + ( 1ULL << 31 ) ) & 0xFFFFFFFF00000000ULL );
    const double   R       = ( ZHigh * Inverse - 1.0 ) + ( Z - ZHigh ) * Inverse;
    const double   T1      = KDouble * TableValue( Crt::Tables::Ln2High ) + TableValue( Entry[ 1 ] );
    const double   T2      = T1 + R;
    const double   Square  = R * R;
    const double   Fourth  = Square * Square;
    const double   Series =
        Square * R * ( ( 1.0 / 3 - 0.25 * R ) + Square * ( 0.2 - 1.0 / 6 * R ) + Fourth * ( 1.0 / 7 - 0.125 * R ) );
    const double Low    = KDouble * TableValue( Crt::Tables::Ln2Low ) +
                          TableValue( Entry[ 2 ] ) +
                          ( ( T1 - T2 ) + R ) -
                          0.5 * Square +
                          Series;
    const double Result = T2 + Low;

    Tail = T2 - Result + Low;

    return Result;
}

static double
LogPair(
    _In_ double High,
    _In_ double Low,
    _Out_ double& Tail
    )
{
    double       Inner     = 0.0;
    const double Logarithm = LogFast( AsBits( High ), 0, Inner );
    double       Sum       = 0.0;

    TwoSum( Logarithm, Inner + Low / High, Sum, Tail );

    return Sum;
}

static double
SquareRootPair(
    _In_ double High,
    _In_ double Low,
    _Out_ double& Tail
    )
{
    const double Root    = SquareRoot( High );
    double       Product = 0.0;
    double       Error   = 0.0;

    if ( Root == 0.0 )
    {
        Tail = 0.0;
        return Root;
    }

    TwoProduct( Root, Root, Product, Error );

    Tail = ( ( ( High - Product ) - Error ) + Low ) / ( Root + Root );

    return Root;
}

static double
DividePair(
    _In_ double NumeratorHigh,
    _In_ double NumeratorLow,
    _In_ double DenominatorHigh,
    _In_ double DenominatorLow,
    _Out_ double& Tail
    )
{
    const double Quotient = NumeratorHigh / DenominatorHigh;
    double       Product  = 0.0;
    double       Error    = 0.0;

    TwoProduct( Quotient, DenominatorHigh, Product, Error );

    const double Remainder = ( ( NumeratorHigh - Product ) - Error ) + NumeratorLow - Quotient * DenominatorLow;
    const double Second    = Remainder / DenominatorHigh;
    const double Result    = Quotient + Second;

    Tail = Second - ( Result - Quotient );

    return Result;
}

static double
Expm1Pair(
    _In_ double Value,
    _Out_ double& Tail
    )
{
    double Sum   = 0.0;
    double Error = 0.0;

    if ( ( AsBits( Value ) & ~SignMask ) < AsBits( 0.34657359027997264 ) )
    {
        const double X           = Value;
        double       Square      = 0.0;
        double       SquareError = 0.0;

        TwoProduct( X, X, Square, SquareError );

        const double Cube =
            Square *
            X *
            ( 1.0 / 6 +
                X * ( 1.0 / 24 +
                        X * ( 1.0 / 120 +
                                X * ( 1.0 / 720 +
                                        X * ( 1.0 / 5040 +
                                                X * ( 1.0 / 40320 +
                                                        X * ( 1.0 / 362880 +
                                                                X * ( 1.0 / 3628800 +
                                                                        X * ( 1.0 / 39916800 +
                                                                                X * ( 1.0 / 479001600 +
                                                                                        X * ( 1.0 /
                                                                                                6227020800 ) ) ) ) ) ) ) ) ) ) );

        TwoSum( X, 0.5 * Square, Sum, Error );

        const double Low    = Error + 0.5 * SquareError + Cube;
        const double Result = Sum + Low;

        Tail = Low - ( Result - Sum );

        return Result;
    }

    const double Scaled  = TableValue( Crt::Tables::InverseLn2N ) * Value;
    const double Integer = NearestInteger( Scaled );
    const LONG   K       = static_cast< LONG >( Integer );
    const double R =
        ( Value - Integer * TableValue( Crt::Tables::Ln2NHigh ) ) - Integer * TableValue( Crt::Tables::Ln2NLow );
    const ULONG  Index    = static_cast< ULONG >( K ) & 127;
    const LONG   Exponent = K >> 7;
    const double Square   = R * R;
    const double Taylor =
        R + Square * ( 0.5 + R * ( 1.0 / 6 + R * ( 1.0 / 24 + R * ( 1.0 / 120 + R * ( 1.0 / 720 ) ) ) ) );
    const double Fraction = TableValue( Crt::Tables::Exp[ Index ][ 0 ] ) + Taylor;
    const double Scale    = AsDouble(
        Crt::Tables::Exp[ Index ][ 1 ] + ( static_cast< ULONG64 >( static_cast< LONG64 >( Exponent ) ) << 52 )
    );

    TwoSum( Scale, -1.0, Sum, Error );

    const double Low    = Error + Scale * Fraction;
    const double Result = Sum + Low;

    Tail = Low - ( Result - Sum );

    return Result;
}

double
Crt::Math::Sqrt(
    _In_ double Value
    ) noexcept
{
    return SquareRoot( Value );
}

double
Crt::Math::Fabs(
    _In_ double Value
    ) noexcept
{
    return AsDouble( AsBits( Value ) & ~SignMask );
}

double
Crt::Math::Copysign(
    _In_ double Magnitude,
    _In_ double Sign
    ) noexcept
{
    return AsDouble( ( AsBits( Magnitude ) & ~SignMask ) | ( AsBits( Sign ) & SignMask ) );
}

double
Crt::Math::Rint(
    _In_ double Value
    ) noexcept
{
    return CrtRint( Value );
}

double
Crt::Math::Floor(
    _In_ double Value
    ) noexcept
{
    return CrtFloor( Value );
}

double
Crt::Math::Ceil(
    _In_ double Value
    ) noexcept
{
    return CrtCeil( Value );
}

double
Crt::Math::Trunc(
    _In_ double Value
    ) noexcept
{
    return CrtTrunc( Value );
}

double
Crt::Math::Round(
    _In_ double Value
    ) noexcept
{
    const ULONG64 Bits = AsBits( Value );

    if ( ( ( Bits >> 52 ) & 0x7FF ) >= 1075 )
    {
        return Value;
    }

    const double Magnitude = AsDouble( Bits & ~SignMask );
    double       Integer   = ( Magnitude + 0x1p52 ) - 0x1p52;

    if ( Integer > Magnitude )
    {
        Integer -= 1.0;
    }

    if ( Magnitude - Integer >= 0.5 )
    {
        Integer += 1.0;
    }

    return AsDouble( AsBits( Integer ) | ( Bits & SignMask ) );
}

static LONG64
IntegralToInteger(
    _In_ double Integral
    )
{
    const ULONG64 Bits  = AsBits( Integral );
    const LONG    Field = static_cast< LONG >( ( Bits >> 52 ) & 0x7FF );

    if ( Field < 1023 )
    {
        return 0;
    }

    if ( Field >= 1023 + 63 )
    {
        return static_cast< LONG64 >( SignMask );
    }

    const ULONG64 Significand = ( Bits & FractionMask ) | ( 1ULL << 52 );
    const LONG    Shift       = Field - 1075;
    const ULONG64 Magnitude   = Shift >= 0 ? Significand << Shift : Significand >> -Shift;

    return static_cast< LONG64 >( ( Bits & SignMask ) != 0 ? 0 - Magnitude : Magnitude );
}

LONG64
Crt::Math::LlRound(
    _In_ double Value
    ) noexcept
{
    return IntegralToInteger( Round( Value ) );
}

LONG64
Crt::Math::LlRint(
    _In_ double Value
    ) noexcept
{
    return IntegralToInteger( Rint( Value ) );
}

double
Crt::Math::Fmod(
    _In_ double Left,
    _In_ double Right
    ) noexcept
{
    const ULONG64 LeftBits       = AsBits( Left );
    const ULONG64 RightBits      = AsBits( Right );
    LONG          LeftField      = static_cast< LONG >( ( LeftBits >> 52 ) & 0x7FF );
    LONG          RightField     = static_cast< LONG >( ( RightBits >> 52 ) & 0x7FF );
    const ULONG64 Sign           = LeftBits & SignMask;
    const bool    RightNotNumber = ( RightBits << 1 ) > ( Infinity << 1 );

    if ( ( RightBits << 1 ) == 0 || RightNotNumber || LeftField == 0x7FF )
    {
        if ( ( LeftBits << 1 ) > ( Infinity << 1 ) )
        {
            return Left + Left;
        }

        return RightNotNumber ? Right + Right : AsDouble( QuietNan );
    }

    if ( ( LeftBits << 1 ) <= ( RightBits << 1 ) )
    {
        return ( LeftBits << 1 ) == ( RightBits << 1 ) ? AsDouble( Sign ) : Left;
    }

    ULONG64 LeftSignificand  = ( LeftBits & FractionMask ) | ( 1ULL << 52 );
    ULONG64 RightSignificand = ( RightBits & FractionMask ) | ( 1ULL << 52 );

    if ( LeftField == 0 )
    {
        const ULONG Shift = Crt::CountLeadingZeros64( LeftBits << 12 ) + 1;

        LeftSignificand = ( LeftBits & FractionMask ) << Shift;
        LeftField       = 1 - static_cast< LONG >( Shift );
    }

    if ( RightField == 0 )
    {
        const ULONG Shift = Crt::CountLeadingZeros64( RightBits << 12 ) + 1;

        RightSignificand = ( RightBits & FractionMask ) << Shift;
        RightField       = 1 - static_cast< LONG >( Shift );
    }

    ULONG64 Remainder = LeftSignificand % RightSignificand;
    LONG    Gap       = LeftField - RightField;

    while ( Gap > 0 && Remainder != 0 )
    {
        const LONG Step = Gap < 11 ? Gap : 11;

        Remainder  = ( Remainder << Step ) % RightSignificand;
        Gap       -= Step;
    }

    if ( Remainder == 0 )
    {
        return AsDouble( Sign );
    }

    const ULONG Shift = Crt::CountLeadingZeros64( Remainder ) - 11;
    LONG        Field = RightField - static_cast< LONG >( Shift );

    Remainder <<= Shift;

    if ( Field > 0 )
    {
        return AsDouble( ( Remainder - ( 1ULL << 52 ) ) | ( static_cast< ULONG64 >( Field ) << 52 ) | Sign );
    }

    return AsDouble( ( Remainder >> ( 1 - Field ) ) | Sign );
}

double
Crt::Math::Modf(
    _In_ double Value,
    _Out_ double* Integer
    ) noexcept
{
    const ULONG64 Bits = AsBits( Value );

    if ( ( ( Bits >> 52 ) & 0x7FF ) >= 1075 )
    {
        *Integer = Value;

        return ( Bits << 1 ) > ( Infinity << 1 ) ? Value : AsDouble( Bits & SignMask );
    }

    const double Whole = Trunc( Value );

    *Integer = Whole;

    return Copysign( Value - Whole, Value );
}

double
Crt::Math::Frexp(
    _In_ double Value,
    _Out_ INT* Exponent
    ) noexcept
{
    ULONG64 Bits   = AsBits( Value );
    LONG    Field  = static_cast< LONG >( ( Bits >> 52 ) & 0x7FF );
    LONG    Adjust = 0;

    if ( Field == 0x7FF || ( Bits << 1 ) == 0 )
    {
        *Exponent = 0;
        return Value;
    }

    if ( Field == 0 )
    {
        Bits   = AsBits( Value * 0x1p64 );
        Field  = static_cast< LONG >( ( Bits >> 52 ) & 0x7FF );
        Adjust = -64;
    }

    *Exponent = Field - 1022 + Adjust;

    return AsDouble( ( Bits & ~( 0x7FFULL << 52 ) ) | ( 1022ULL << 52 ) );
}

double
Crt::Math::Ldexp(
    _In_ double Value,
    _In_ INT Exponent
    ) noexcept
{
    double Result = Value;

    if ( Exponent > 1023 )
    {
        Result   *= 0x1p1023;
        Exponent -= 1023;

        if ( Exponent > 1023 )
        {
            Result   *= 0x1p1023;
            Exponent -= 1023;

            if ( Exponent > 1023 )
            {
                Exponent = 1023;
            }
        }
    }
    else if ( Exponent < -1022 )
    {
        Result   *= 0x1p-969;
        Exponent += 969;

        if ( Exponent < -1022 )
        {
            Result   *= 0x1p-969;
            Exponent += 969;

            if ( Exponent < -1022 )
            {
                Exponent = -1022;
            }
        }
    }

    return Result * PowerOfTwo( Exponent );
}

double
Crt::Math::Fmin(
    _In_ double Left,
    _In_ double Right
    ) noexcept
{
    if ( Left != Left )
    {
        return Right;
    }

    if ( Right != Right )
    {
        return Left;
    }

    if ( Left == Right )
    {
        return ( AsBits( Left ) & SignMask ) != 0 ? Left : Right;
    }

    return Left < Right ? Left : Right;
}

double
Crt::Math::Fmax(
    _In_ double Left,
    _In_ double Right
    ) noexcept
{
    if ( Left != Left )
    {
        return Right;
    }

    if ( Right != Right )
    {
        return Left;
    }

    if ( Left == Right )
    {
        return ( AsBits( Left ) & SignMask ) != 0 ? Right : Left;
    }

    return Left > Right ? Left : Right;
}

double
Crt::Math::Fdim(
    _In_ double Left,
    _In_ double Right
    ) noexcept
{
    if ( Left != Left || Right != Right )
    {
        return Left + Right;
    }

    return Left > Right ? Left - Right : 0.0;
}

double
Crt::Math::NextAfter(
    _In_ double From,
    _In_ double Toward
    ) noexcept
{
    if ( From != From || Toward != Toward )
    {
        return From + Toward;
    }

    if ( From == Toward )
    {
        return Toward;
    }

    const ULONG64 Bits = AsBits( From );

    if ( ( Bits << 1 ) == 0 )
    {
        return AsDouble( ( AsBits( Toward ) & SignMask ) | 1 );
    }

    const bool Up = ( From < Toward ) == ( ( Bits & SignMask ) == 0 );

    return AsDouble( Up ? Bits + 1 : Bits - 1 );
}

double
Crt::Math::Hypot(
    _In_ double Left,
    _In_ double Right
    ) noexcept
{
    ULONG64 Larger  = AsBits( Left ) & ~SignMask;
    ULONG64 Smaller = AsBits( Right ) & ~SignMask;

    if ( Larger < Smaller )
    {
        const ULONG64 Swap = Larger;

        Larger  = Smaller;
        Smaller = Swap;
    }

    const LONG LargerField  = static_cast< LONG >( Larger >> 52 );
    const LONG SmallerField = static_cast< LONG >( Smaller >> 52 );
    double     X            = AsDouble( Larger );
    double     Y            = AsDouble( Smaller );

    if ( SmallerField == 0x7FF )
    {
        return Y;
    }

    if ( LargerField == 0x7FF || Smaller == 0 )
    {
        return X;
    }

    if ( LargerField - SmallerField > 64 )
    {
        return X + Y;
    }

    double Scale = 1.0;

    if ( LargerField > 0x3FF + 510 )
    {
        Scale  = 0x1p700;
        X     *= 0x1p-700;
        Y     *= 0x1p-700;
    }
    else if ( SmallerField < 0x3FF - 450 )
    {
        Scale  = 0x1p-700;
        X     *= 0x1p700;
        Y     *= 0x1p700;
    }

    double LargeHigh = 0.0;
    double LargeLow  = 0.0;
    double SmallHigh = 0.0;
    double SmallLow  = 0.0;

    TwoProduct( X, X, LargeHigh, LargeLow );
    TwoProduct( Y, Y, SmallHigh, SmallLow );

    double Sum   = 0.0;
    double Error = 0.0;
    double Tail  = 0.0;

    TwoSum( LargeHigh, SmallHigh, Sum, Error );

    const double Root = SquareRootPair( Sum, Error + LargeLow + SmallLow, Tail );

    return Scale * ( Root + Tail );
}

double
Crt::Math::Cbrt(
    _In_ double Value
    ) noexcept
{
    constexpr ULONG Bias1 = 715094163;
    constexpr ULONG Bias2 = 696219795;

    ULONG64 Bits = AsBits( Value );
    ULONG   High = static_cast< ULONG >( Bits >> 32 ) & 0x7FFFFFFF;

    if ( High >= 0x7FF00000 )
    {
        return Value + Value;
    }

    if ( High < 0x00100000 )
    {
        Bits = AsBits( Value * 0x1p54 );
        High = static_cast< ULONG >( Bits >> 32 ) & 0x7FFFFFFF;

        if ( High == 0 )
        {
            return Value;
        }

        High = High / 3 + Bias2;
    }
    else
    {
        High = High / 3 + Bias1;
    }

    double Estimate = AsDouble( ( Bits & SignMask ) | ( static_cast< ULONG64 >( High ) << 32 ) );
    double Ratio    = ( Estimate * Estimate ) * ( Estimate / Value );

    Estimate = Estimate * ( ( CubeP0 + Ratio * ( CubeP1 + Ratio * CubeP2 ) ) +
                              ( ( Ratio * Ratio ) * Ratio ) * ( CubeP3 + Ratio * CubeP4 ) );
    Estimate = AsDouble( ( AsBits( Estimate ) + 0x80000000ULL ) & 0xFFFFFFFFC0000000ULL );

    const double Square = Estimate * Estimate;
    double       Step   = Value / Square;
    const double Twice  = Estimate + Estimate;

    Step = ( Step - Estimate ) / ( Twice + Step );

    return Estimate + Estimate * Step;
}

double
Crt::Math::Exp(
    _In_ double Value
    ) noexcept
{
    return ExpCore( Value, 0.0, 0 );
}

double
Crt::Math::Exp2(
    _In_ double Value
    ) noexcept
{
    if ( Value != Value )
    {
        return Value + Value;
    }

    if ( Value >= 1024.0 )
    {
        return AsDouble( Infinity );
    }

    if ( Value < -1076.0 )
    {
        return 0.0;
    }

    const double Integer = NearestInteger( Value * 128.0 );
    const double R       = ( Value - Integer * ( 1.0 / 128 ) ) * TableValue( Crt::Tables::Ln2 );

    return ExpScaled( static_cast< LONG >( Integer ), R, 0 );
}

double
Crt::Math::Expm1(
    _In_ double Value
    ) noexcept
{
    if ( Value != Value )
    {
        return Value + Value;
    }

    if ( Fabs( Value ) < 0x1p-54 )
    {
        return Value;
    }

    if ( Value < -38.0 )
    {
        return -1.0;
    }

    if ( Value > 709.0 )
    {
        return ExpCore( Value, 0.0, 0 );
    }

    double Tail = 0.0;

    return Expm1Pair( Value, Tail );
}

static bool
PrepareLogarithm(
    _In_ double Value,
    _Out_ ULONG64& Bits,
    _Out_ LONG& Adjust,
    _Out_ double& Special
    )
{
    Bits    = AsBits( Value );
    Adjust  = 0;
    Special = 0.0;

    if ( ( Bits << 1 ) == 0 )
    {
        Special = AsDouble( Infinity | SignMask );
        return false;
    }

    if ( ( Bits & SignMask ) != 0 )
    {
        Special = ( Bits << 1 ) > ( Infinity << 1 ) ? Value + Value : AsDouble( QuietNan );
        return false;
    }

    if ( ( Bits >> 52 ) == 0x7FF )
    {
        Special = Value + Value;
        return false;
    }

    if ( ( Bits >> 52 ) == 0 )
    {
        Bits   = AsBits( Value * 0x1p52 );
        Adjust = -52;
    }

    return true;
}

double
Crt::Math::Log(
    _In_ double Value
    ) noexcept
{
    ULONG64 Bits    = 0;
    LONG    Adjust  = 0;
    double  Special = 0.0;
    double  Tail    = 0.0;

    if ( !PrepareLogarithm( Value, Bits, Adjust, Special ) )
    {
        return Special;
    }

    return LogFast( Bits, Adjust, Tail );
}

static double
ScaledLogarithm(
    _In_ double Value,
    _In_ double High,
    _In_ double Low
    )
{
    ULONG64 Bits    = 0;
    LONG    Adjust  = 0;
    double  Special = 0.0;
    double  Tail    = 0.0;

    if ( !PrepareLogarithm( Value, Bits, Adjust, Special ) )
    {
        return Special;
    }

    const double Logarithm = LogFast( Bits, Adjust, Tail );
    const double Upper     = AsDouble( AsBits( Logarithm ) & 0xFFFFFFFFF8000000ULL );
    const double Exact     = Upper * High;

    return Exact + ( ( Logarithm - Upper ) * High + ( Logarithm * Low + Tail * ( High + Low ) ) );
}

double
Crt::Math::Log2(
    _In_ double Value
    ) noexcept
{
    return ScaledLogarithm( Value, 0x1.7154768000000p+0, -0x1.6a3e80f444178p-27 );
}

double
Crt::Math::Log10(
    _In_ double Value
    ) noexcept
{
    return ScaledLogarithm( Value, 0x1.bcb7b18000000p-2, -0x1.6c8d78e6acaa4p-29 );
}

double
Crt::Math::Log1p(
    _In_ double Value
    ) noexcept
{
    if ( Value != Value )
    {
        return Value + Value;
    }

    if ( Fabs( Value ) < 0x1p-54 )
    {
        return Value;
    }

    if ( Value <= -1.0 )
    {
        return Value == -1.0 ? AsDouble( Infinity | SignMask ) : AsDouble( QuietNan );
    }

    if ( Value == AsDouble( Infinity ) )
    {
        return Value;
    }

    double Sum   = 0.0;
    double Error = 0.0;
    double Tail  = 0.0;

    TwoSum( 1.0, Value, Sum, Error );

    return LogPair( Sum, Error, Tail );
}

static ULONG
IntegerKind(
    _In_ ULONG64 Bits
    )
{
    const LONG Field = static_cast< LONG >( ( Bits >> 52 ) & 0x7FF );

    if ( Field < 0x3FF )
    {
        return ( Bits << 1 ) == 0 ? 2 : 0;
    }

    if ( Field > 0x3FF + 52 )
    {
        return 2;
    }

    const ULONG Shift = static_cast< ULONG >( 0x3FF + 52 - Field );

    if ( ( Bits & ( ( 1ULL << Shift ) - 1 ) ) != 0 )
    {
        return 0;
    }

    return ( ( Bits >> Shift ) & 1 ) != 0 ? 1 : 2;
}

double
Crt::Math::Pow(
    _In_ double Base,
    _In_ double Exponent
    ) noexcept
{
    const ULONG64 BaseBits     = AsBits( Base );
    const ULONG64 ExponentBits = AsBits( Exponent );

    if ( ( ExponentBits << 1 ) == 0 || BaseBits == 0x3FF0000000000000ULL )
    {
        return 1.0;
    }

    if ( ( BaseBits << 1 ) > ( Infinity << 1 ) || ( ExponentBits << 1 ) > ( Infinity << 1 ) )
    {
        return Base + Exponent;
    }

    const ULONG   Kind             = IntegerKind( ExponentBits );
    const bool    Negative         = ( BaseBits & SignMask ) != 0;
    const ULONG64 Magnitude        = BaseBits & ~SignMask;
    const bool    ExponentNegative = ( ExponentBits & SignMask ) != 0;
    const ULONG64 ResultSign       = Negative && Kind == 1 ? SignMask : 0;

    if ( ( ExponentBits << 1 ) == ( Infinity << 1 ) )
    {
        if ( Magnitude == 0x3FF0000000000000ULL )
        {
            return 1.0;
        }

        const bool Above = Magnitude > 0x3FF0000000000000ULL;

        return Above != ExponentNegative ? AsDouble( Infinity ) : 0.0;
    }

    if ( Magnitude == 0 || Magnitude == Infinity )
    {
        const bool Large = ( Magnitude == Infinity ) != ExponentNegative;

        return AsDouble( ( Large ? Infinity : 0 ) | ResultSign );
    }

    if ( Negative && Kind == 0 )
    {
        return AsDouble( QuietNan );
    }

    ULONG64 Bits   = Magnitude;
    LONG    Adjust = 0;

    if ( ( Bits >> 52 ) == 0 )
    {
        Bits   = AsBits( AsDouble( Bits ) * 0x1p52 );
        Adjust = -52;
    }

    double       Tail      = 0.0;
    const double Logarithm = LogDoubleDouble( Bits, Adjust, Tail );

    const double ExponentHigh  = AsDouble( ExponentBits & 0xFFFFFFFFF8000000ULL );
    const double ExponentLow   = Exponent - ExponentHigh;
    const double LogarithmHigh = AsDouble( AsBits( Logarithm ) & 0xFFFFFFFFF8000000ULL );
    const double LogarithmLow  = Logarithm - LogarithmHigh + Tail;
    const double ProductHigh   = ExponentHigh * LogarithmHigh;
    const double ProductLow    = ExponentLow * LogarithmHigh + Exponent * LogarithmLow;
    const double Result        = ExpCore( ProductHigh, ProductLow, 0 );

    return AsDouble( AsBits( Result ) | ResultSign );
}

static double
KernelSin(
    _In_ double X,
    _In_ double Y,
    _In_ bool HasTail
    )
{
    const double Z = X * X;
    const double W = Z * Z;
    const double R = S2 + Z * ( S3 + Z * S4 ) + Z * W * ( S5 + Z * S6 );
    const double V = Z * X;

    if ( !HasTail )
    {
        return X + V * ( S1 + Z * R );
    }

    return X - ( ( Z * ( 0.5 * Y - V * R ) - Y ) - V * S1 );
}

static double
KernelCos(
    _In_ double X,
    _In_ double Y
    )
{
    const double Z    = X * X;
    const double W    = Z * Z;
    const double R    = Z * ( C1 + Z * ( C2 + Z * C3 ) ) + W * W * ( C4 + Z * ( C5 + Z * C6 ) );
    const double Half = 0.5 * Z;
    const double One  = 1.0 - Half;

    return One + ( ( ( 1.0 - One ) - Half ) + ( Z * R - X * Y ) );
}

static double
KernelTan(
    _In_ double X,
    _In_ double Y,
    _In_ bool Odd
    )
{
    const double* T        = TangentCoefficients;
    const ULONG   High     = HighWord( X );
    const bool    Big      = ( High & 0x7FFFFFFF ) >= 0x3FE59428;
    const bool    Negative = ( High >> 31 ) != 0;

    if ( Big )
    {
        if ( Negative )
        {
            X = -X;
            Y = -Y;
        }

        X = ( QuarterPi - X ) + ( QuarterPiLo - Y );
        Y = 0.0;
    }

    const double Z = X * X;
    const double W = Z * Z;
    double       R = T[ 1 ] + W * ( T[ 3 ] + W * ( T[ 5 ] + W * ( T[ 7 ] + W * ( T[ 9 ] + W * T[ 11 ] ) ) ) );
    double       V = Z * ( T[ 2 ] + W * ( T[ 4 ] + W * ( T[ 6 ] + W * ( T[ 8 ] + W * ( T[ 10 ] + W * T[ 12 ] ) ) ) ) );
    double       S = Z * X;

    R = Y + Z * ( S * ( R + V ) + Y ) + S * T[ 0 ];

    const double Sum = X + R;

    if ( Big )
    {
        S = Odd ? -1.0 : 1.0;
        V = S - 2.0 * ( X + ( R - Sum * Sum / ( Sum + S ) ) );

        return Negative ? -V : V;
    }

    if ( !Odd )
    {
        return Sum;
    }

    const double SumHigh     = ClearLowWord( Sum );
    const double Remainder   = R - ( SumHigh - X );
    const double Inverse     = -1.0 / Sum;
    const double InverseHigh = ClearLowWord( Inverse );

    return InverseHigh + Inverse * ( 1.0 + InverseHigh * SumHigh + InverseHigh * Remainder );
}

static ULONG64
TwoOverPiBits(
    _In_ LONG Offset
    )
{
    if ( Offset <= -64 )
    {
        return 0;
    }

    if ( Offset < 0 )
    {
        return TwoOverPiBits( 0 ) >> -Offset;
    }

    const ULONG Index = static_cast< ULONG >( Offset ) / 64;
    const ULONG Shift = static_cast< ULONG >( Offset ) % 64;
    ULONG64     Value = Crt::Tables::TwoOverPi[ Index ] << Shift;

    if ( Shift != 0 )
    {
        Value |= Crt::Tables::TwoOverPi[ Index + 1 ] >> ( 64 - Shift );
    }

    return Value;
}

static LONG
ReduceHalfPi(
    _In_ double Value,
    _Out_ double& High,
    _Out_ double& Low
    )
{
    const ULONG64 Bits  = AsBits( Value );
    const LONG    Field = static_cast< LONG >( ( Bits >> 52 ) & 0x7FF );

    if ( Field < 0x3FF + 20 )
    {
        constexpr double HalfPi1Tail = 0x1.0b4611a626331p-34;
        constexpr double HalfPi2Tail = 0x1.3198a2e037073p-69;

        const double Integer = NearestInteger( Value * TableValue( Crt::Tables::InverseHalfPi ) );
        double       Rest    = Value - Integer * TableValue( Crt::Tables::HalfPi1 );
        double       Product = Integer * HalfPi1Tail;
        double       Result  = Rest - Product;

        if ( Field - static_cast< LONG >( ( AsBits( Result ) >> 52 ) & 0x7FF ) > 16 )
        {
            const double Previous = Rest;

            Product = Integer * TableValue( Crt::Tables::HalfPi2 );
            Rest    = Previous - Product;
            Product = Integer * HalfPi2Tail - ( ( Previous - Rest ) - Product );
            Result  = Rest - Product;

            if ( Field - static_cast< LONG >( ( AsBits( Result ) >> 52 ) & 0x7FF ) > 49 )
            {
                const double Second = Rest;

                Product = Integer * TableValue( Crt::Tables::HalfPi3 );
                Rest    = Second - Product;
                Product = Integer * TableValue( Crt::Tables::HalfPi3Tail ) - ( ( Second - Rest ) - Product );
                Result  = Rest - Product;
            }
        }

        High = Result;
        Low  = ( Rest - Result ) - Product;

        return static_cast< LONG >( Integer );
    }

    const LONG    Binary      = Field - 1075;
    const ULONG64 Significand = ( Bits & FractionMask ) | ( 1ULL << 52 );
    const ULONG64 Window2     = TwoOverPiBits( Binary - 2 );
    const ULONG64 Window1     = TwoOverPiBits( Binary + 62 );
    const ULONG64 Window0     = TwoOverPiBits( Binary + 126 );
    ULONG64       High0       = 0;
    ULONG64       High1       = 0;
    const ULONG64 Product0    = Crt::MultiplyFull( Significand, Window0, High0 );
    const ULONG64 Low1        = Crt::MultiplyFull( Significand, Window1, High1 );
    const ULONG64 Product1    = Low1 + High0;
    const ULONG64 Product2    = Significand * Window2 + High1 + ( Product1 < Low1 ? 1 : 0 );
    LONG          Quadrant    = static_cast< LONG >( Product2 >> 62 );
    ULONG64       A           = ( Product2 << 2 ) | ( Product1 >> 62 );
    ULONG64       B           = ( Product1 << 2 ) | ( Product0 >> 62 );
    bool          Negate      = false;

    if ( ( A >> 63 ) != 0 )
    {
        Quadrant += 1;
        A         = ~A;
        B         = ~B + 1;
        A        += B == 0 ? 1 : 0;
        Negate    = true;
    }

    LONG Lost = 0;

    if ( A == 0 )
    {
        A    = B;
        B    = 0;
        Lost = 64;
    }

    const ULONG Zeros = Crt::CountLeadingZeros64( A );

    if ( Zeros != 0 )
    {
        A = ( A << Zeros ) | ( B >> ( 64 - Zeros ) );
        B = B << Zeros;
    }

    const LONG   Scale = static_cast< LONG >( Zeros ) + Lost;
    const double FractionHigh =
        AsDouble( ( static_cast< ULONG64 >( 1022 - Scale ) << 52 ) | ( ( A >> 11 ) & FractionMask ) );
    const double FractionLow = SmallToDouble( ( ( A & 0x7FF ) << 42 ) | ( B >> 22 ) ) * PowerOfTwo( -106 - Scale );
    double       Product     = 0.0;
    double       Error       = 0.0;

    TwoProduct( FractionHigh, HalfPiHi, Product, Error );

    Error += FractionHigh * HalfPiLo + FractionLow * HalfPiHi;
    High   = Product + Error;
    Low    = ( Product - High ) + Error;

    if ( Negate != ( ( Bits & SignMask ) != 0 ) )
    {
        High = -High;
        Low  = -Low;
    }

    return ( Bits & SignMask ) != 0 ? -Quadrant : Quadrant;
}

double
Crt::Math::Sin(
    _In_ double Value
    ) noexcept
{
    const ULONG High = HighWord( Value ) & 0x7FFFFFFF;

    if ( High <= 0x3FE921FB )
    {
        return High < 0x3E500000 ? Value : KernelSin( Value, 0.0, false );
    }

    if ( High >= 0x7FF00000 )
    {
        return ( AsBits( Value ) << 1 ) > ( Infinity << 1 ) ? Value + Value : AsDouble( QuietNan );
    }

    double     Reduced = 0.0;
    double     Tail    = 0.0;
    const LONG Count   = ReduceHalfPi( Value, Reduced, Tail );

    switch ( Count & 3 )
    {
        case 0:
            return KernelSin( Reduced, Tail, true );

        case 1:
            return KernelCos( Reduced, Tail );

        case 2:
            return -KernelSin( Reduced, Tail, true );

        default:
            return -KernelCos( Reduced, Tail );
    }
}

double
Crt::Math::Cos(
    _In_ double Value
    ) noexcept
{
    const ULONG High = HighWord( Value ) & 0x7FFFFFFF;

    if ( High <= 0x3FE921FB )
    {
        return High < 0x3E46A09E ? 1.0 : KernelCos( Value, 0.0 );
    }

    if ( High >= 0x7FF00000 )
    {
        return ( AsBits( Value ) << 1 ) > ( Infinity << 1 ) ? Value + Value : AsDouble( QuietNan );
    }

    double     Reduced = 0.0;
    double     Tail    = 0.0;
    const LONG Count   = ReduceHalfPi( Value, Reduced, Tail );

    switch ( Count & 3 )
    {
        case 0:
            return KernelCos( Reduced, Tail );

        case 1:
            return -KernelSin( Reduced, Tail, true );

        case 2:
            return -KernelCos( Reduced, Tail );

        default:
            return KernelSin( Reduced, Tail, true );
    }
}

double
Crt::Math::Tan(
    _In_ double Value
    ) noexcept
{
    const ULONG High = HighWord( Value ) & 0x7FFFFFFF;

    if ( High <= 0x3FE921FB )
    {
        return High < 0x3E400000 ? Value : KernelTan( Value, 0.0, false );
    }

    if ( High >= 0x7FF00000 )
    {
        return ( AsBits( Value ) << 1 ) > ( Infinity << 1 ) ? Value + Value : AsDouble( QuietNan );
    }

    double     Reduced = 0.0;
    double     Tail    = 0.0;
    const LONG Count   = ReduceHalfPi( Value, Reduced, Tail );

    return KernelTan( Reduced, Tail, ( Count & 1 ) != 0 );
}

static double
ArcSineRatio(
    _In_ double Z
    )
{
    const double P = Z * ( PS0 + Z * ( PS1 + Z * ( PS2 + Z * ( PS3 + Z * ( PS4 + Z * PS5 ) ) ) ) );
    const double Q = 1.0 + Z * ( QS1 + Z * ( QS2 + Z * ( QS3 + Z * QS4 ) ) );

    return P / Q;
}

double
Crt::Math::Asin(
    _In_ double Value
    ) noexcept
{
    const ULONG64 Bits = AsBits( Value );
    const ULONG   Full = static_cast< ULONG >( Bits >> 32 );
    const ULONG   High = Full & 0x7FFFFFFF;

    if ( High >= 0x3FF00000 )
    {
        if ( ( ( High - 0x3FF00000 ) | static_cast< ULONG >( Bits ) ) == 0 )
        {
            return Value * HalfPiHi + 0x1p-120;
        }

        return ( Bits << 1 ) > ( Infinity << 1 ) ? Value + Value : AsDouble( QuietNan );
    }

    if ( High < 0x3FE00000 )
    {
        if ( High < 0x3E500000 )
        {
            return Value;
        }

        return Value + Value * ArcSineRatio( Value * Value );
    }

    const double Z      = ( 1.0 - Fabs( Value ) ) * 0.5;
    const double S      = SquareRoot( Z );
    const double R      = ArcSineRatio( Z );
    double       Result = 0.0;

    if ( High >= 0x3FEF3333 )
    {
        Result = HalfPiHi - ( 2.0 * ( S + S * R ) - HalfPiLo );
    }
    else
    {
        const double F = ClearLowWord( S );
        const double C = ( Z - F * F ) / ( S + F );

        Result = 0.5 * HalfPiHi - ( 2.0 * S * R - ( HalfPiLo - 2.0 * C ) - ( 0.5 * HalfPiHi - 2.0 * F ) );
    }

    return ( Full >> 31 ) != 0 ? -Result : Result;
}

double
Crt::Math::Acos(
    _In_ double Value
    ) noexcept
{
    const ULONG64 Bits = AsBits( Value );
    const ULONG   Full = static_cast< ULONG >( Bits >> 32 );
    const ULONG   High = Full & 0x7FFFFFFF;

    if ( High >= 0x3FF00000 )
    {
        if ( ( ( High - 0x3FF00000 ) | static_cast< ULONG >( Bits ) ) == 0 )
        {
            return ( Full >> 31 ) != 0 ? 2.0 * HalfPiHi + 0x1p-120 : 0.0;
        }

        return ( Bits << 1 ) > ( Infinity << 1 ) ? Value + Value : AsDouble( QuietNan );
    }

    if ( High < 0x3FE00000 )
    {
        if ( High <= 0x3C600000 )
        {
            return HalfPiHi + 0x1p-120;
        }

        return HalfPiHi - ( Value - ( HalfPiLo - Value * ArcSineRatio( Value * Value ) ) );
    }

    if ( ( Full >> 31 ) != 0 )
    {
        const double Z = ( 1.0 + Value ) * 0.5;
        const double S = SquareRoot( Z );
        const double W = ArcSineRatio( Z ) * S - HalfPiLo;

        return 2.0 * ( HalfPiHi - ( S + W ) );
    }

    const double Z     = ( 1.0 - Value ) * 0.5;
    const double S     = SquareRoot( Z );
    const double High2 = ClearLowWord( S );
    const double C     = ( Z - High2 * High2 ) / ( S + High2 );
    const double W     = ArcSineRatio( Z ) * S + C;

    return 2.0 * ( High2 + W );
}

static double
ArcTangentPair(
    _In_ double Value,
    _Out_ double& Tail
    )
{
    const double* A     = ArcTangentCoefficients;
    const ULONG   High  = HighWord( Value );
    LONG          Index = -1;
    double        X     = Value;

    if ( High >= 0x44100000 )
    {
        Tail = ArcTangentLow[ 3 ];
        return ArcTangentHigh[ 3 ];
    }

    if ( High < 0x3DC00000 )
    {
        Tail = 0.0;
        return Value;
    }

    if ( High >= 0x3FDC0000 )
    {
        if ( High < 0x3FF30000 )
        {
            if ( High < 0x3FE60000 )
            {
                Index = 0;
                X     = ( 2.0 * X - 1.0 ) / ( 2.0 + X );
            }
            else
            {
                Index = 1;
                X     = ( X - 1.0 ) / ( X + 1.0 );
            }
        }
        else if ( High < 0x40038000 )
        {
            Index = 2;
            X     = ( X - 1.5 ) / ( 1.0 + 1.5 * X );
        }
        else
        {
            Index = 3;
            X     = -1.0 / X;
        }
    }

    const double Z   = X * X;
    const double W   = Z * Z;
    const double Odd = Z * ( A[ 0 ] + W * ( A[ 2 ] + W * ( A[ 4 ] + W * ( A[ 6 ] + W * ( A[ 8 ] + W * A[ 10 ] ) ) ) ) );
    const double Even = W * ( A[ 1 ] + W * ( A[ 3 ] + W * ( A[ 5 ] + W * ( A[ 7 ] + W * A[ 9 ] ) ) ) );

    if ( Index < 0 )
    {
        Tail = -X * ( Odd + Even );
        return X;
    }

    Tail = X - ( X * ( Odd + Even ) - ArcTangentLow[ Index ] );

    return ArcTangentHigh[ Index ];
}

double
Crt::Math::Atan(
    _In_ double Value
    ) noexcept
{
    const ULONG64 Bits = AsBits( Value );

    if ( ( Bits << 1 ) > ( Infinity << 1 ) )
    {
        return Value + Value;
    }

    double       Tail   = 0.0;
    const double High   = ArcTangentPair( AsDouble( Bits & ~SignMask ), Tail );
    const double Result = High + Tail;

    return ( Bits & SignMask ) != 0 ? -Result : Result;
}

double
Crt::Math::Atan2(
    _In_ double Y,
    _In_ double X
    ) noexcept
{
    if ( X != X || Y != Y )
    {
        return X + Y;
    }

    const ULONG64 XBits = AsBits( X );
    const ULONG64 YBits = AsBits( Y );

    if ( XBits == 0x3FF0000000000000ULL )
    {
        return Atan( Y );
    }

    const ULONG Quadrant = static_cast< ULONG >( YBits >> 63 ) | static_cast< ULONG >( ( XBits >> 62 ) & 2 );
    const ULONG XHigh    = static_cast< ULONG >( XBits >> 32 ) & 0x7FFFFFFF;
    const ULONG YHigh    = static_cast< ULONG >( YBits >> 32 ) & 0x7FFFFFFF;

    if ( ( YBits << 1 ) == 0 )
    {
        switch ( Quadrant )
        {
            case 0:
            case 1:
                return Y;

            case 2:
                return Pi;

            default:
                return -Pi;
        }
    }

    if ( ( XBits << 1 ) == 0 )
    {
        return ( Quadrant & 1 ) != 0 ? -HalfPiHi : HalfPiHi;
    }

    if ( ( XBits << 1 ) == ( Infinity << 1 ) )
    {
        if ( ( YBits << 1 ) == ( Infinity << 1 ) )
        {
            switch ( Quadrant )
            {
                case 0:
                    return QuarterPi;

                case 1:
                    return -QuarterPi;

                case 2:
                    return 3.0 * QuarterPi;

                default:
                    return -3.0 * QuarterPi;
            }
        }

        switch ( Quadrant )
        {
            case 0:
                return 0.0;

            case 1:
                return -0.0;

            case 2:
                return Pi;

            default:
                return -Pi;
        }
    }

    if ( XHigh + ( 64U << 20 ) < YHigh || ( YBits << 1 ) == ( Infinity << 1 ) )
    {
        return ( Quadrant & 1 ) != 0 ? -HalfPiHi : HalfPiHi;
    }

    double High = 0.0;
    double Tail = 0.0;

    if ( ( Quadrant & 2 ) == 0 || YHigh + ( 64U << 20 ) >= XHigh )
    {
        const double Numerator   = Fabs( Y );
        const double Denominator = Fabs( X );
        const double Ratio       = Numerator / Denominator;

        High = ArcTangentPair( Ratio, Tail );

        if ( XHigh > 0x06000000 && XHigh < 0x7A000000 && YHigh > 0x06000000 && YHigh < 0x7A000000 && Ratio > 0x1p-900 )
        {
            double Product = 0.0;
            double Error   = 0.0;

            TwoProduct( Ratio, Denominator, Product, Error );

            Tail += ( ( ( Numerator - Product ) - Error ) / Denominator ) / ( 1.0 + Ratio * Ratio );
        }
    }

    if ( ( Quadrant & 2 ) == 0 )
    {
        const double Result = High + Tail;

        return ( Quadrant & 1 ) != 0 ? -Result : Result;
    }

    double Difference = 0.0;
    double Error      = 0.0;

    TwoSum( Pi, -High, Difference, Error );

    const double Result = Difference + ( Error + ( PiLo - Tail ) );

    return ( Quadrant & 1 ) != 0 ? -Result : Result;
}

double
Crt::Math::Sinh(
    _In_ double Value
    ) noexcept
{
    const ULONG64 Bits      = AsBits( Value );
    const double  Magnitude = AsDouble( Bits & ~SignMask );
    double        Result    = 0.0;

    if ( Magnitude != Magnitude )
    {
        return Value + Value;
    }

    if ( Magnitude < 0x1p-26 )
    {
        return Value;
    }

    if ( Magnitude > 22.0 )
    {
        Result = ExpCore( Magnitude, 0.0, -1 );
    }
    else
    {
        double       Low         = 0.0;
        const double High        = Expm1Pair( Magnitude, Low );
        double       Divisor     = 0.0;
        double       DivisorLow  = 0.0;
        double       QuotientLow = 0.0;

        TwoSum( High, 1.0, Divisor, DivisorLow );

        const double Quotient = DividePair( High, Low, Divisor, DivisorLow + Low, QuotientLow );
        double       Sum      = 0.0;
        double       Error    = 0.0;

        TwoSum( High, Quotient, Sum, Error );

        Result = 0.5 * ( Sum + ( Error + Low + QuotientLow ) );
    }

    return ( Bits & SignMask ) != 0 ? -Result : Result;
}

double
Crt::Math::Cosh(
    _In_ double Value
    ) noexcept
{
    const double Magnitude = Fabs( Value );

    if ( Magnitude != Magnitude )
    {
        return Value + Value;
    }

    if ( Magnitude < 0x1p-27 )
    {
        return 1.0;
    }

    if ( Magnitude > 22.0 )
    {
        return ExpCore( Magnitude, 0.0, -1 );
    }

    double       Low            = 0.0;
    const double High           = Expm1Pair( Magnitude, Low );
    double       Exponential    = 0.0;
    double       ExponentialLow = 0.0;
    double       InverseLow     = 0.0;

    TwoSum( High, 1.0, Exponential, ExponentialLow );
    ExponentialLow += Low;

    const double Inverse = DividePair( 1.0, 0.0, Exponential, ExponentialLow, InverseLow );
    double       Sum     = 0.0;
    double       Error   = 0.0;

    TwoSum( Exponential, Inverse, Sum, Error );

    return 0.5 * ( Sum + ( Error + ExponentialLow + InverseLow ) );
}

double
Crt::Math::Tanh(
    _In_ double Value
    ) noexcept
{
    const ULONG64 Bits      = AsBits( Value );
    const double  Magnitude = AsDouble( Bits & ~SignMask );
    double        Result    = 1.0;

    if ( Magnitude != Magnitude )
    {
        return Value + Value;
    }

    if ( Magnitude < 0x1p-28 )
    {
        return Value;
    }

    if ( Magnitude <= 20.0 )
    {
        double       Low        = 0.0;
        const double High       = Expm1Pair( 2.0 * Magnitude, Low );
        double       Divisor    = 0.0;
        double       DivisorLow = 0.0;
        double       Tail       = 0.0;

        TwoSum( High, 2.0, Divisor, DivisorLow );

        Result = DividePair( High, Low, Divisor, DivisorLow + Low, Tail );
    }

    return ( Bits & SignMask ) != 0 ? -Result : Result;
}

static double
LogPlusLn2(
    _In_ double Value
    )
{
    double       Tail      = 0.0;
    const double Logarithm = LogPair( Value, 0.0, Tail );
    double       Sum       = 0.0;
    double       Error     = 0.0;

    TwoSum( Logarithm, TableValue( Crt::Tables::Ln2High ), Sum, Error );

    return Sum + ( Error + Tail + TableValue( Crt::Tables::Ln2Low ) );
}

double
Crt::Math::Asinh(
    _In_ double Value
    ) noexcept
{
    const ULONG64 Bits      = AsBits( Value );
    const double  Magnitude = AsDouble( Bits & ~SignMask );
    double        Result    = Magnitude;

    if ( Magnitude != Magnitude || Magnitude == AsDouble( Infinity ) )
    {
        return Value + Value;
    }

    if ( Magnitude > 0x1p28 )
    {
        Result = LogPlusLn2( Magnitude );
    }
    else if ( Magnitude >= 0x1p-28 )
    {
        double Square      = 0.0;
        double SquareError = 0.0;
        double Sum         = 0.0;
        double SumError    = 0.0;
        double RootLow     = 0.0;
        double Argument    = 0.0;
        double ArgumentLow = 0.0;
        double Tail        = 0.0;

        TwoProduct( Magnitude, Magnitude, Square, SquareError );
        TwoSum( Square, 1.0, Sum, SumError );

        const double Root = SquareRootPair( Sum, SumError + SquareError, RootLow );

        TwoSum( Magnitude, Root, Argument, ArgumentLow );

        Result = LogPair( Argument, ArgumentLow + RootLow, Tail );
        Result = Result + Tail;
    }

    return ( Bits & SignMask ) != 0 ? -Result : Result;
}

double
Crt::Math::Acosh(
    _In_ double Value
    ) noexcept
{
    if ( Value != Value )
    {
        return Value + Value;
    }

    if ( Value < 1.0 )
    {
        return AsDouble( QuietNan );
    }

    if ( Value == AsDouble( Infinity ) )
    {
        return Value;
    }

    if ( Value > 0x1p28 )
    {
        return LogPlusLn2( Value );
    }

    double Square      = 0.0;
    double SquareError = 0.0;
    double Difference  = 0.0;
    double Error       = 0.0;
    double RootLow     = 0.0;
    double Argument    = 0.0;
    double ArgumentLow = 0.0;
    double Tail        = 0.0;

    TwoProduct( Value, Value, Square, SquareError );
    TwoSum( Square, -1.0, Difference, Error );

    const double Root = SquareRootPair( Difference, Error + SquareError, RootLow );

    TwoSum( Value, Root, Argument, ArgumentLow );

    const double Result = LogPair( Argument, ArgumentLow + RootLow, Tail );

    return Result + Tail;
}

double
Crt::Math::Atanh(
    _In_ double Value
    ) noexcept
{
    const ULONG64 Bits      = AsBits( Value );
    const double  Magnitude = AsDouble( Bits & ~SignMask );

    if ( Magnitude != Magnitude )
    {
        return Value + Value;
    }

    if ( Magnitude >= 1.0 )
    {
        return Magnitude == 1.0 ? AsDouble( Infinity | ( Bits & SignMask ) ) : AsDouble( QuietNan );
    }

    if ( Magnitude < 0x1p-28 )
    {
        return Value;
    }

    double Numerator      = 0.0;
    double NumeratorLow   = 0.0;
    double Denominator    = 0.0;
    double DenominatorLow = 0.0;
    double QuotientLow    = 0.0;
    double Tail           = 0.0;

    TwoSum( 1.0, Magnitude, Numerator, NumeratorLow );
    TwoSum( 1.0, -Magnitude, Denominator, DenominatorLow );

    const double Quotient = DividePair( Numerator, NumeratorLow, Denominator, DenominatorLow, QuotientLow );
    const double Result   = 0.5 * ( LogPair( Quotient, QuotientLow, Tail ) + Tail );

    return ( Bits & SignMask ) != 0 ? -Result : Result;
}
