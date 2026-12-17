#include "Crt/Text/Number.h"
#include "Crt/Core/Word.h"
#include "Crt/Memory/Memory.h"
#include "Crt/Text/NumberTables.h"

static constexpr Crt::Internal::BinaryFormat DoubleFormat = { 52, 1023, 310, -330 };
static constexpr Crt::Internal::BinaryFormat FloatFormat  = { 23, 127, 40, -50 };
static constexpr ULONG64                     Mask63       = ( 1ULL << 63 ) - 1;
static constexpr ULONG                       Billion      = 1000000000;
static constexpr ULONG                       MaximumShift = 60;

static constexpr double ExactPowersOfTen[] = {
    1e0,
    1e1,
    1e2,
    1e3,
    1e4,
    1e5,
    1e6,
    1e7,
    1e8,
    1e9,
    1e10,
    1e11,
    1e12,
    1e13,
    1e14,
    1e15,
    1e16,
    1e17,
    1e18,
    1e19,
    1e20,
    1e21,
    1e22,
};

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

static ULONG64
InfinityBits(
    _In_ const Crt::Internal::BinaryFormat& Format
    )
{
    return static_cast< ULONG64 >( 2 * Format.MaximumExponent + 1 ) << Format.SignificandBits;
}

static double
SmallToDouble(
    _In_ ULONG64 Value
    )
{
    return static_cast< double >( static_cast< ULONG >( Value >> 32 ) ) * 4294967296.0 +
           static_cast< double >( static_cast< ULONG >( Value ) );
}

static bool
IsDigit(
    _In_ ULONG Character
    )
{
    return Character - '0' < 10;
}

static ULONG
DigitValue(
    _In_ ULONG Character
    )
{
    if ( Character - '0' < 10 )
    {
        return Character - '0';
    }

    if ( ( Character | 0x20 ) - 'a' < 26 )
    {
        return ( Character | 0x20 ) - 'a' + 10;
    }

    return 36;
}

static constexpr CHAR DigitPairs[] = "0001020304050607080910111213141516171819"
                                     "2021222324252627282930313233343536373839"
                                     "4041424344454647484950515253545556575859"
                                     "6061626364656667686970717273747576777879"
                                     "8081828384858687888990919293949596979899";

static VOID
WriteEightDigits(
    _In_ ULONG Value,
    _Out_writes_( 8 ) PSTR End
    )
{
    const ULONG High    = Value / 10000;
    const ULONG Low     = Value - High * 10000;
    const ULONG Pairs[] = { High / 100, High % 100, Low / 100, Low % 100 };

    for ( ULONG Index = 0; Index < 4; Index++ )
    {
        End[ -8 + 2 * static_cast< LONG >( Index ) ]     = DigitPairs[ 2 * Pairs[ Index ] ];
        End[ -8 + 2 * static_cast< LONG >( Index ) + 1 ] = DigitPairs[ 2 * Pairs[ Index ] + 1 ];
    }
}

static SIZE_T
WriteDecimalBackward(
    _In_ ULONG64 Value,
    _Out_writes_to_ptr_( End ) PSTR End
    )
{
    PSTR Cursor = End;

    while ( Value >= 100000000 )
    {
        const ULONG64 Quotient = Value / 100000000;

        WriteEightDigits( static_cast< ULONG >( Value - Quotient * 100000000 ), Cursor );
        Cursor -= 8;
        Value   = Quotient;
    }

    ULONG Small = static_cast< ULONG >( Value );

    while ( Small >= 100 )
    {
        const ULONG Pair = Small % 100;

        Small     /= 100;
        *--Cursor  = DigitPairs[ 2 * Pair + 1 ];
        *--Cursor  = DigitPairs[ 2 * Pair ];
    }

    if ( Small >= 10 )
    {
        *--Cursor = DigitPairs[ 2 * Small + 1 ];
        *--Cursor = DigitPairs[ 2 * Small ];
    }
    else
    {
        *--Cursor = static_cast< CHAR >( '0' + Small );
    }

    return static_cast< SIZE_T >( End - Cursor );
}

static ULONG64
PowerOfFive(
    _In_ ULONG Power
    )
{
    ULONG64 Value = 1;

    for ( ULONG Index = 0; Index < Power; Index++ )
    {
        Value *= 5;
    }

    return Value;
}

static bool
FitsWithPowerOfFive(
    _In_ ULONG64 Value,
    _In_ ULONG Power
    )
{
    ULONG64 High = 0;

    ( VOID ) Crt::MultiplyFull( Value, PowerOfFive( Power ), High );

    return High == 0;
}

static SIZE_T
StripTrailingZeros(
    _In_reads_( Count ) const CHAR* Digits,
    _In_ SIZE_T Count
    )
{
    while ( Count != 0 && Digits[ Count - 1 ] == '0' )
    {
        Count--;
    }

    return Count;
}

static SIZE_T
StoreSignificand(
    _In_ ULONG64 Significand,
    _In_ LONG Power,
    _Out_writes_( 17 ) PSTR Digits,
    _Out_ INT& Exponent
    )
{
    CHAR         Buffer[ 24 ];
    const SIZE_T Count = WriteDecimalBackward( Significand, Buffer + sizeof( Buffer ) );
    const SIZE_T Kept  = StripTrailingZeros( Buffer + sizeof( Buffer ) - Count, Count );

    memcpy( Digits, Buffer + sizeof( Buffer ) - Count, Kept );
    Exponent = static_cast< INT >( Count ) + Power;

    return Kept;
}

static VOID
BigSet(
    _Out_ Crt::Internal::BigInteger& Number,
    _In_ ULONG64 Value
    )
{
    Number.Limbs[ 0 ] = static_cast< ULONG >( Value );
    Number.Limbs[ 1 ] = static_cast< ULONG >( Value >> 32 );
    Number.Count      = Number.Limbs[ 1 ] != 0 ? 2 : 1;

    if ( Value == 0 )
    {
        Number.Count = 0;
    }
}

static VOID
BigMultiplySmall(
    _Inout_ Crt::Internal::BigInteger& Number,
    _In_ ULONG Factor
    )
{
    ULONG64 Carry = 0;

    for ( ULONG Index = 0; Index < Number.Count; Index++ )
    {
        const ULONG64 Product = static_cast< ULONG64 >( Number.Limbs[ Index ] ) * Factor + Carry;

        Number.Limbs[ Index ] = static_cast< ULONG >( Product );
        Carry                 = Product >> 32;
    }

    if ( Carry != 0 && Number.Count < Crt::Internal::BigIntegerLimbCount )
    {
        Number.Limbs[ Number.Count ]  = static_cast< ULONG >( Carry );
        Number.Count                 += 1;
    }
}

static VOID
BigMultiplyPowerOfFive(
    _Inout_ Crt::Internal::BigInteger& Number,
    _In_ ULONG Power
    )
{
    constexpr ULONG FivePowers[] =
        { 1, 5, 25, 125, 625, 3125, 15625, 78125, 390625, 1953125, 9765625, 48828125, 244140625, 1220703125 };

    while ( Power >= 13 )
    {
        BigMultiplySmall( Number, FivePowers[ 13 ] );
        Power -= 13;
    }

    if ( Power != 0 )
    {
        BigMultiplySmall( Number, FivePowers[ Power ] );
    }
}

static VOID
BigShiftLeft(
    _Inout_ Crt::Internal::BigInteger& Number,
    _In_ ULONG Shift
    )
{
    const ULONG LimbShift = Shift / 32;
    const ULONG BitShift  = Shift % 32;

    if ( Number.Count == 0 )
    {
        return;
    }

    ULONG Count = Number.Count + LimbShift + ( BitShift != 0 ? 1 : 0 );

    if ( Count > Crt::Internal::BigIntegerLimbCount )
    {
        Count = Crt::Internal::BigIntegerLimbCount;
    }

    for ( ULONG Index = Count; Index-- > 0; )
    {
        const LONG Source = static_cast< LONG >( Index ) - static_cast< LONG >( LimbShift );
        ULONG      Limb   = 0;

        if ( Source >= 0 && Source < static_cast< LONG >( Number.Count ) )
        {
            Limb = Number.Limbs[ Source ] << BitShift;
        }

        if ( BitShift != 0 && Source - 1 >= 0 && Source - 1 < static_cast< LONG >( Number.Count ) )
        {
            Limb |= Number.Limbs[ Source - 1 ] >> ( 32 - BitShift );
        }

        Number.Limbs[ Index ] = Limb;
    }

    while ( Count != 0 && Number.Limbs[ Count - 1 ] == 0 )
    {
        Count--;
    }

    Number.Count = Count;
}

static ULONG
BigDivideByBillion(
    _Inout_ Crt::Internal::BigInteger& Number
    )
{
    ULONG64 Remainder = 0;

    for ( ULONG Index = Number.Count; Index-- > 0; )
    {
        const ULONG64 Dividend = ( Remainder << 32 ) | Number.Limbs[ Index ];
        const ULONG64 Quotient = Dividend / Billion;

        Number.Limbs[ Index ] = static_cast< ULONG >( Quotient );
        Remainder             = Dividend - Quotient * Billion;
    }

    while ( Number.Count != 0 && Number.Limbs[ Number.Count - 1 ] == 0 )
    {
        Number.Count--;
    }

    return static_cast< ULONG >( Remainder );
}

SIZE_T
Crt::Internal::ExactDecimal(
    _In_ double Value,
    _Out_writes_( DecimalDigitCapacity ) PSTR Digits,
    _Out_ INT& Exponent
    ) noexcept
{
    const ULONG64 Bits        = AsBits( Value );
    const ULONG   Field       = static_cast< ULONG >( Bits >> 52 ) & 0x7FF;
    ULONG64       Significand = Bits & ( ( 1ULL << 52 ) - 1 );
    LONG          Binary      = -1074;

    if ( Field != 0 )
    {
        Significand |= 1ULL << 52;
        Binary       = static_cast< LONG >( Field ) - 1075;
    }

    const ULONG Zeros   = Crt::CountTrailingZeros64( Significand );
    Significand       >>= Zeros;
    Binary             += static_cast< LONG >( Zeros );

    PSTR const End   = Digits + DecimalDigitCapacity;
    SIZE_T     Count = 0;
    LONG       Power = 0;

    if ( Binary >= 0 && Binary <= 11 )
    {
        Count = WriteDecimalBackward( Significand << Binary, End );
    }
    else if ( Binary < 0 && Binary >= -27 && FitsWithPowerOfFive( Significand, static_cast< ULONG >( -Binary ) ) )
    {
        Count = WriteDecimalBackward( Significand * PowerOfFive( static_cast< ULONG >( -Binary ) ), End );
        Power = Binary;
    }
    else
    {
        BigInteger Number;

        BigSet( Number, Significand );

        if ( Binary > 0 )
        {
            BigShiftLeft( Number, static_cast< ULONG >( Binary ) );
        }
        else
        {
            BigMultiplyPowerOfFive( Number, static_cast< ULONG >( -Binary ) );
            Power = Binary;
        }

        PSTR Cursor = End;

        for ( ;; )
        {
            ULONG Chunk = BigDivideByBillion( Number );

            if ( Number.Count == 0 )
            {
                do
                {
                    *--Cursor  = static_cast< CHAR >( '0' + Chunk % 10 );
                    Chunk     /= 10;
                } while ( Chunk != 0 );

                break;
            }

            for ( ULONG Index = 0; Index < 9; Index++ )
            {
                *--Cursor  = static_cast< CHAR >( '0' + Chunk % 10 );
                Chunk     /= 10;
            }
        }

        Count = static_cast< SIZE_T >( End - Cursor );
    }

    memmove( Digits, End - Count, Count );
    Exponent = static_cast< INT >( Count ) + Power;

    return StripTrailingZeros( Digits, Count );
}

SIZE_T
Crt::Internal::RoundDecimal(
    _Inout_updates_( Count ) PSTR Digits,
    _In_ SIZE_T Count,
    _In_ LONG64 Keep,
    _Inout_ INT& Exponent
    ) noexcept
{
    if ( Keep >= static_cast< LONG64 >( Count ) )
    {
        return Count;
    }

    if ( Keep < 0 )
    {
        return 0;
    }

    const SIZE_T Position = static_cast< SIZE_T >( Keep );
    bool         RoundUp  = Digits[ Position ] > '5';

    if ( Digits[ Position ] == '5' )
    {
        RoundUp = Position + 1 < Count || ( Position != 0 && ( Digits[ Position - 1 ] - '0' ) % 2 == 1 );
    }

    if ( !RoundUp )
    {
        return StripTrailingZeros( Digits, Position );
    }

    for ( SIZE_T Index = Position; Index-- > 0; )
    {
        if ( Digits[ Index ] != '9' )
        {
            Digits[ Index ] = static_cast< CHAR >( Digits[ Index ] + 1 );
            return Index + 1;
        }
    }

    Digits[ 0 ]  = '1';
    Exponent    += 1;

    return 1;
}

static ULONG64
RoundToOdd(
    _In_ ULONG64 High,
    _In_ ULONG64 Low,
    _In_ ULONG64 Scaled
    )
{
    ULONG64 LowProduct  = 0;
    ULONG64 HighProduct = 0;

    ( VOID ) Crt::MultiplyFull( Low, Scaled, LowProduct );

    const ULONG64 Product = Crt::MultiplyFull( High, Scaled, HighProduct );
    const ULONG64 Middle  = ( Product >> 1 ) + LowProduct;

    return ( HighProduct + ( Middle >> 63 ) ) | ( ( ( Middle & Mask63 ) + Mask63 ) >> 63 );
}

SIZE_T
Crt::Internal::ShortestDecimal(
    _In_ double Value,
    _Out_writes_( 17 ) PSTR Digits,
    _Out_ INT& Exponent
    ) noexcept
{
    const ULONG64 Bits     = AsBits( Value );
    const ULONG64 Fraction = Bits & ( ( 1ULL << 52 ) - 1 );
    const ULONG   Field    = static_cast< ULONG >( Bits >> 52 ) & 0x7FF;
    ULONG64       C        = Fraction;
    LONG          Q        = -1074;

    if ( Field != 0 )
    {
        C = Fraction | ( 1ULL << 52 );
        Q = static_cast< LONG >( Field ) - 1075;

        if ( Q < 0 && Q > -53 )
        {
            const ULONG   Shift   = static_cast< ULONG >( -Q );
            const ULONG64 Integer = C >> Shift;

            if ( ( Integer << Shift ) == C )
            {
                return StoreSignificand( Integer, 0, Digits, Exponent );
            }
        }
    }

    const ULONG64 Odd   = C & 1;
    const ULONG64 Cb    = C << 2;
    const ULONG64 Cbr   = Cb + 2;
    ULONG64       Cbl   = Cb - 2;
    LONG          Power = ( Q * 1262611 ) >> 22;

    if ( C == ( 1ULL << 52 ) && Q != -1074 )
    {
        Cbl   = Cb - 1;
        Power = ( Q * 1262611 - 524031 ) >> 22;
    }

    const LONG     Shift = Q + ( ( -Power * 1741647 ) >> 19 ) + 2;
    const ULONG64* Five  = Crt::Tables::PowersOfFive[ -Power - Crt::Tables::PowerOfFiveMinimum ];
    ULONG64        GLow  = ( ( Five[ 0 ] << 62 ) | ( Five[ 1 ] >> 2 ) ) + 1;
    const ULONG64  GHigh = ( Five[ 0 ] >> 2 ) + ( GLow == 0 ? 1 : 0 );
    const ULONG64  G1    = ( GHigh << 1 ) | ( GLow >> 63 );
    const ULONG64  G0    = GLow & Mask63;
    const ULONG64  Vb    = RoundToOdd( G1, G0, Cb << Shift );
    const ULONG64  Vbl   = RoundToOdd( G1, G0, Cbl << Shift );
    const ULONG64  Vbr   = RoundToOdd( G1, G0, Cbr << Shift );
    const ULONG64  S     = Vb >> 2;

    if ( S >= 10 )
    {
        const ULONG64 Sp10        = 10 * ( S / 10 );
        const ULONG64 Tp10        = Sp10 + 10;
        const bool    LowerInside = Vbl + Odd <= Sp10 << 2;
        const bool    UpperInside = ( Tp10 << 2 ) + Odd <= Vbr;

        if ( LowerInside != UpperInside )
        {
            return StoreSignificand( LowerInside ? Sp10 : Tp10, Power, Digits, Exponent );
        }
    }

    const ULONG64 T           = S + 1;
    const bool    LowerInside = Vbl + Odd <= S << 2;
    const bool    UpperInside = ( T << 2 ) + Odd <= Vbr;

    if ( LowerInside != UpperInside )
    {
        return StoreSignificand( LowerInside ? S : T, Power, Digits, Exponent );
    }

    const LONG64 Difference = static_cast< LONG64 >( Vb - ( ( S + T ) << 1 ) );

    return StoreSignificand( Difference < 0 || ( Difference == 0 && ( S & 1 ) == 0 ) ? S : T, Power, Digits, Exponent );
}

static ULONG64
RoundToBinary(
    _In_ ULONG64 High,
    _In_ ULONG64 Middle,
    _In_ ULONG64 Low,
    _In_ LONG64 Binary,
    _In_ const Crt::Internal::BinaryFormat& Format
    )
{
    const LONG64 Top             = 191 + Binary;
    const LONG64 MinimumExponent = 1 - Format.MaximumExponent;

    if ( Top > Format.MaximumExponent )
    {
        return InfinityBits( Format );
    }

    LONG64 Kept = Format.SignificandBits + 1;

    if ( Top < MinimumExponent )
    {
        Kept -= MinimumExponent - Top;
    }

    if ( Kept < 0 )
    {
        return 0;
    }

    if ( Kept == 0 )
    {
        return ( High << 1 ) != 0 || Middle != 0 || Low != 0 ? 1 : 0;
    }

    const ULONG Shift  = static_cast< ULONG >( 64 - Kept );
    ULONG64     Kept64 = High >> Shift;
    const bool  Half   = ( ( High >> ( Shift - 1 ) ) & 1 ) != 0;
    const bool  Sticky = ( High & ( ( 1ULL << ( Shift - 1 ) ) - 1 ) ) != 0 || Middle != 0 || Low != 0;

    if ( Half && ( Sticky || ( Kept64 & 1 ) != 0 ) )
    {
        Kept64++;
    }

    if ( Top < MinimumExponent )
    {
        return Kept64;
    }

    return ( static_cast< ULONG64 >( Top + Format.MaximumExponent - 1 ) << Format.SignificandBits ) + Kept64;
}

static VOID
RoundProduct(
    _In_ ULONG64 W,
    _In_ LONG Q,
    _In_ const Crt::Internal::BinaryFormat& Format,
    _Out_ ULONG64& Lower,
    _Out_ ULONG64& Upper
    )
{
    const ULONG    Zeros          = Crt::CountLeadingZeros64( W );
    const ULONG64  Normalized     = W << Zeros;
    const ULONG64* Five           = Crt::Tables::PowersOfFive[ Q - Crt::Tables::PowerOfFiveMinimum ];
    ULONG64        LowHigh        = 0;
    ULONG64        HighHigh       = 0;
    const ULONG64  LowLow         = Crt::MultiplyFull( Normalized, Five[ 1 ], LowHigh );
    const ULONG64  HighLow        = Crt::MultiplyFull( Normalized, Five[ 0 ], HighHigh );
    const ULONG64  Middle         = LowHigh + HighLow;
    const ULONG64  High           = HighHigh + ( Middle < LowHigh ? 1 : 0 );
    const LONG64   Binary         = ( ( static_cast< LONG64 >( Q ) * 217706 ) >> 16 ) - 127 - Zeros;
    const ULONG64  UpperLow       = LowLow + Normalized;
    const ULONG64  UpperMiddle    = Middle + ( UpperLow < LowLow ? 1 : 0 );
    const ULONG64  UpperHigh      = High + ( UpperMiddle < Middle ? 1 : 0 );
    const ULONG64  Ends[ 2 ][ 3 ] = {
        { High, Middle, LowLow },
        { UpperHigh, UpperMiddle, UpperLow },
    };
    ULONG64 Results[ 2 ];

    for ( ULONG Index = 0; Index < 2; Index++ )
    {
        ULONG64 P2    = Ends[ Index ][ 0 ];
        ULONG64 P1    = Ends[ Index ][ 1 ];
        ULONG64 P0    = Ends[ Index ][ 2 ];
        LONG64  Scale = Binary;

        if ( ( P2 >> 63 ) == 0 )
        {
            P2      = ( P2 << 1 ) | ( P1 >> 63 );
            P1      = ( P1 << 1 ) | ( P0 >> 63 );
            P0    <<= 1;
            Scale  -= 1;
        }

        Results[ Index ] = RoundToBinary( P2, P1, P0, Scale, Format );
    }

    Lower = Results[ 0 ];
    Upper = Q >= 0 && Q <= 55 ? Results[ 0 ] : Results[ 1 ];
}

static VOID
DecimalTrim(
    _Inout_ Crt::Internal::DecimalNumber& Number
    )
{
    while ( Number.Count > 0 && Number.Digits[ Number.Count - 1 ] == 0 )
    {
        Number.Count--;
    }

    if ( Number.Count == 0 )
    {
        Number.Point = 0;
    }
}

static VOID
DecimalShiftRight(
    _Inout_ Crt::Internal::DecimalNumber& Number,
    _In_ ULONG Shift
    )
{
    LONG    Read  = 0;
    LONG    Write = 0;
    ULONG64 Value = 0;

    for ( ; ( Value >> Shift ) == 0; Read++ )
    {
        if ( Read >= Number.Count )
        {
            if ( Value == 0 )
            {
                Number.Count = 0;
                return;
            }

            while ( ( Value >> Shift ) == 0 )
            {
                Value *= 10;
                Read++;
            }

            break;
        }

        Value = Value * 10 + Number.Digits[ Read ];
    }

    Number.Point -= Read - 1;

    const ULONG64 Mask = ( 1ULL << Shift ) - 1;

    for ( ; Read < Number.Count; Read++ )
    {
        const ULONG64 Digit = Value >> Shift;

        Value                    &= Mask;
        Number.Digits[ Write++ ]  = static_cast< UCHAR >( Digit );
        Value                     = Value * 10 + Number.Digits[ Read ];
    }

    while ( Value > 0 )
    {
        const ULONG64 Digit = Value >> Shift;

        Value &= Mask;

        if ( Write < static_cast< LONG >( Crt::Internal::DecimalDigitCapacity ) )
        {
            Number.Digits[ Write++ ] = static_cast< UCHAR >( Digit );
        }
        else if ( Digit > 0 )
        {
            Number.Truncated = true;
        }

        Value *= 10;
    }

    Number.Count = Write;
    DecimalTrim( Number );
}

static VOID
DecimalShiftLeft(
    _Inout_ Crt::Internal::DecimalNumber& Number,
    _In_ ULONG Shift
    )
{
    constexpr LONG Capacity = static_cast< LONG >( Crt::Internal::DecimalDigitCapacity );

    const LONG Growth = static_cast< LONG >( Shift * 30103 / 100000 + 1 );
    LONG       Write  = Number.Count + Growth;
    ULONG64    Value  = 0;

    for ( LONG Read = Number.Count - 1; Read >= 0; Read-- )
    {
        Value += static_cast< ULONG64 >( Number.Digits[ Read ] ) << Shift;

        const ULONG64 Quotient  = Value / 10;
        const ULONG64 Remainder = Value - Quotient * 10;

        Write--;

        if ( Write < Capacity )
        {
            Number.Digits[ Write ] = static_cast< UCHAR >( Remainder );
        }
        else if ( Remainder != 0 )
        {
            Number.Truncated = true;
        }

        Value = Quotient;
    }

    while ( Value > 0 )
    {
        const ULONG64 Quotient  = Value / 10;
        const ULONG64 Remainder = Value - Quotient * 10;

        Write--;

        if ( Write < Capacity )
        {
            Number.Digits[ Write ] = static_cast< UCHAR >( Remainder );
        }
        else if ( Remainder != 0 )
        {
            Number.Truncated = true;
        }

        Value = Quotient;
    }

    LONG Count = Number.Count + Growth;

    if ( Count > Capacity )
    {
        Count = Capacity;
    }

    if ( Write > 0 )
    {
        memmove( Number.Digits, Number.Digits + Write, static_cast< SIZE_T >( Count - Write ) );
    }

    Number.Count  = Count - Write;
    Number.Point += Growth - Write;
    DecimalTrim( Number );
}

static VOID
DecimalShift(
    _Inout_ Crt::Internal::DecimalNumber& Number,
    _In_ LONG Shift
    )
{
    if ( Number.Count == 0 )
    {
        return;
    }

    while ( Shift > static_cast< LONG >( MaximumShift ) )
    {
        DecimalShiftLeft( Number, MaximumShift );
        Shift -= MaximumShift;
    }

    if ( Shift > 0 )
    {
        DecimalShiftLeft( Number, static_cast< ULONG >( Shift ) );
    }

    while ( Shift < -static_cast< LONG >( MaximumShift ) )
    {
        DecimalShiftRight( Number, MaximumShift );
        Shift += MaximumShift;
    }

    if ( Shift < 0 )
    {
        DecimalShiftRight( Number, static_cast< ULONG >( -Shift ) );
    }
}

static bool
DecimalShouldRoundUp(
    _In_ const Crt::Internal::DecimalNumber& Number,
    _In_ LONG Position
    )
{
    if ( Position < 0 || Position >= Number.Count )
    {
        return false;
    }

    if ( Number.Digits[ Position ] == 5 && Position + 1 == Number.Count )
    {
        if ( Number.Truncated )
        {
            return true;
        }

        return Position > 0 && Number.Digits[ Position - 1 ] % 2 == 1;
    }

    return Number.Digits[ Position ] >= 5;
}

static ULONG64
DecimalRoundedInteger(
    _In_ const Crt::Internal::DecimalNumber& Number
    )
{
    if ( Number.Point > 20 )
    {
        return ~0ULL;
    }

    ULONG64 Value = 0;
    LONG    Index = 0;

    for ( ; Index < Number.Point && Index < Number.Count; Index++ )
    {
        Value = Value * 10 + Number.Digits[ Index ];
    }

    for ( ; Index < Number.Point; Index++ )
    {
        Value *= 10;
    }

    if ( DecimalShouldRoundUp( Number, Number.Point ) )
    {
        Value++;
    }

    return Value;
}

static ULONG64
DecimalToBits(
    _Inout_ Crt::Internal::DecimalNumber& Number,
    _In_ const Crt::Internal::BinaryFormat& Format
    )
{
    constexpr LONG PowerTable[] = { 1, 3, 6, 9, 13, 16, 19, 23, 26 };
    constexpr LONG PowerCount   = sizeof( PowerTable ) / sizeof( PowerTable[ 0 ] );

    const LONG Bias = -Format.MaximumExponent;

    if ( Number.Count == 0 || Number.Point < -330 )
    {
        return 0;
    }

    if ( Number.Point > 310 )
    {
        return InfinityBits( Format );
    }

    LONG Binary = 0;

    while ( Number.Point > 0 )
    {
        const LONG Shift = Number.Point >= PowerCount ? 27 : PowerTable[ Number.Point ];

        DecimalShift( Number, -Shift );
        Binary += Shift;
    }

    while ( Number.Point < 0 || ( Number.Point == 0 && Number.Digits[ 0 ] < 5 ) )
    {
        const LONG Shift = -Number.Point >= PowerCount ? 27 : PowerTable[ -Number.Point ];

        DecimalShift( Number, Shift );
        Binary -= Shift;
    }

    Binary--;

    if ( Binary < Bias + 1 )
    {
        const LONG Shift = Bias + 1 - Binary;

        DecimalShift( Number, -Shift );
        Binary += Shift;
    }

    if ( Binary - Bias >= 2 * Format.MaximumExponent + 1 )
    {
        return InfinityBits( Format );
    }

    DecimalShift( Number, static_cast< LONG >( Format.SignificandBits + 1 ) );

    ULONG64 Significand = DecimalRoundedInteger( Number );

    if ( Significand == ( 2ULL << Format.SignificandBits ) )
    {
        Significand >>= 1;
        Binary++;

        if ( Binary - Bias >= 2 * Format.MaximumExponent + 1 )
        {
            return InfinityBits( Format );
        }
    }

    if ( ( Significand & ( 1ULL << Format.SignificandBits ) ) == 0 )
    {
        Binary = Bias;
    }

    return ( Significand & ( ( 1ULL << Format.SignificandBits ) - 1 ) ) |
           ( static_cast< ULONG64 >( Binary - Bias ) << Format.SignificandBits );
}

static ULONG64
DecimalToBinary(
    _In_reads_( Count ) const CHAR* Digits,
    _In_ SIZE_T Count,
    _In_ LONG64 Exponent,
    _In_ bool Sticky,
    _In_ const Crt::Internal::BinaryFormat& Format,
    _Out_ bool& OutOfRange
    )
{
    OutOfRange = false;

    if ( Count == 0 )
    {
        return 0;
    }

    if ( Exponent > Format.MaximumDecimalExponent )
    {
        OutOfRange = true;
        return InfinityBits( Format );
    }

    if ( Exponent < Format.MinimumDecimalExponent )
    {
        OutOfRange = true;
        return 0;
    }

    const SIZE_T Leading   = Count < 19 ? Count : 19;
    const bool   Truncated = Sticky || Count > Leading;
    ULONG64      W         = 0;

    for ( SIZE_T Index = 0; Index < Leading; Index++ )
    {
        W = W * 10 + static_cast< ULONG >( Digits[ Index ] - '0' );
    }

    const LONG Q      = static_cast< LONG >( Exponent ) - static_cast< LONG >( Leading );
    ULONG64    Result = 0;
    bool       Known  = false;

    if ( !Truncated && Format.SignificandBits == 52 && W <= ( 1ULL << 53 ) && Q >= -22 && Q <= 22 )
    {
        const double Value =
            Q >= 0 ? SmallToDouble( W ) * ExactPowersOfTen[ Q ] : SmallToDouble( W ) / ExactPowersOfTen[ -Q ];

        Result = AsBits( Value );
        Known  = true;
    }
    else if ( Q >= Crt::Tables::PowerOfFiveMinimum && Q <= 308 )
    {
        ULONG64 Lower = 0;
        ULONG64 Upper = 0;

        RoundProduct( W, Q, Format, Lower, Upper );

        if ( Truncated )
        {
            ULONG64 Ignored = 0;

            RoundProduct( W + 1, Q, Format, Ignored, Upper );
        }

        if ( Lower == Upper )
        {
            Result = Lower;
            Known  = true;
        }
    }

    if ( !Known )
    {
        Crt::Internal::DecimalNumber Number;
        const SIZE_T Stored = Count < Crt::Internal::DecimalDigitCapacity ? Count : Crt::Internal::DecimalDigitCapacity;

        for ( SIZE_T Index = 0; Index < Stored; Index++ )
        {
            Number.Digits[ Index ] = static_cast< UCHAR >( Digits[ Index ] - '0' );
        }

        Number.Count     = static_cast< LONG >( Stored );
        Number.Point     = static_cast< LONG >( Exponent );
        Number.Truncated = Sticky || Stored < Count;

        DecimalTrim( Number );
        Result = DecimalToBits( Number, Format );
    }

    OutOfRange = Result == 0 || Result == InfinityBits( Format );

    return Result;
}

SIZE_T
Crt::Internal::ShortestDecimal(
    _In_ float Value,
    _Out_writes_( 17 ) PSTR Digits,
    _Out_ INT& Exponent
    ) noexcept
{
    CHAR         Exact[ DecimalDigitCapacity ];
    INT          ExactExponent = 0;
    const SIZE_T Count         = ExactDecimal( static_cast< double >( Value ), Exact, ExactExponent );
    const ULONG  Bits          = __builtin_bit_cast( ULONG, Value );

    for ( LONG64 Keep = 1; Keep < 9; Keep++ )
    {
        CHAR         Candidate[ 12 ];
        INT          CandidateExponent = ExactExponent;
        const SIZE_T Window            = static_cast< SIZE_T >( Keep + 1 );
        SIZE_T       Copied            = Count < Window ? Count : Window;

        memcpy( Candidate, Exact, Copied );

        if ( Count > Window )
        {
            Candidate[ Copied++ ] = '1';
        }

        const SIZE_T Rounded    = RoundDecimal( Candidate, Copied, Keep, CandidateExponent );
        bool         OutOfRange = false;

        if (
            Rounded != 0                                                                                     &&
            DecimalToBinary( Candidate, Rounded, CandidateExponent, false, FloatFormat, OutOfRange ) == Bits
           )
        {
            memcpy( Digits, Candidate, Rounded );
            Exponent = CandidateExponent;
            return Rounded;
        }
    }

    const SIZE_T Rounded = RoundDecimal( Exact, Count, 9, ExactExponent );

    memcpy( Digits, Exact, Rounded );
    Exponent = ExactExponent;

    return Rounded;
}

template< typename CharType >
static bool
MatchWord(
    _In_reads_( Length ) const CharType* Text,
    _In_ SIZE_T Length,
    _In_z_ PCSTR Word
    )
{
    SIZE_T Index = 0;

    for ( ; Word[ Index ] != '\0'; Index++ )
    {
        if (
            Index >= Length                                                                           ||
            ( static_cast< ULONG >( Text[ Index ] ) | 0x20 ) != static_cast< ULONG >( Word[ Index ] )
           )
        {
            return false;
        }
    }

    return true;
}

template< typename CharType >
static SIZE_T
ParseExponent(
    _In_reads_( Length ) const CharType* Text,
    _In_ SIZE_T Length,
    _Out_ LONG64& Value
    )
{
    SIZE_T Index    = 0;
    bool   Negative = false;

    Value = 0;

    if ( Index < Length && ( Text[ Index ] == '+' || Text[ Index ] == '-' ) )
    {
        Negative = Text[ Index ] == '-';
        Index++;
    }

    if ( Index >= Length || !IsDigit( static_cast< ULONG >( Text[ Index ] ) ) )
    {
        return 0;
    }

    while ( Index < Length && IsDigit( static_cast< ULONG >( Text[ Index ] ) ) )
    {
        if ( Value < 100000000 )
        {
            Value = Value * 10 + static_cast< LONG64 >( Text[ Index ] - '0' );
        }

        Index++;
    }

    if ( Negative )
    {
        Value = -Value;
    }

    return Index;
}

template< typename CharType >
static SIZE_T
ParseHexadecimal(
    _In_reads_( Length ) const CharType* Text,
    _In_ SIZE_T Length,
    _In_ SIZE_T Start,
    _In_ ULONG Flags,
    _In_ const Crt::Internal::BinaryFormat& Format,
    _Out_ ULONG64& Bits,
    _Out_ bool& OutOfRange
    )
{
    SIZE_T  Index       = Start;
    ULONG64 Significand = 0;
    ULONG   Used        = 0;
    LONG64  Binary      = 0;
    bool    Sticky      = false;
    bool    Point       = false;

    for ( ; Index < Length; Index++ )
    {
        const ULONG Character = static_cast< ULONG >( Text[ Index ] );

        if ( Character == '.' && !Point )
        {
            Point = true;
            continue;
        }

        const ULONG Digit = DigitValue( Character );

        if ( Digit >= 16 )
        {
            break;
        }

        if ( Used == 0 && Digit == 0 )
        {
            Binary -= Point ? 4 : 0;
        }
        else if ( Used < 16 )
        {
            Significand  = ( Significand << 4 ) | Digit;
            Used        += 1;
            Binary      -= Point ? 4 : 0;
        }
        else
        {
            Sticky  = Sticky || Digit != 0;
            Binary += Point ? 0 : 4;
        }
    }

    bool HasExponent = false;

    if (
        ( Flags & Crt::ParseNoExponent ) == 0            &&
        Index + 1 < Length                               &&
        ( Text[ Index ] == 'p' || Text[ Index ] == 'P' )
       )
    {
        LONG64       Explicit   = 0;
        const SIZE_T Characters = ParseExponent( Text + Index + 1, Length - Index - 1, Explicit );

        if ( Characters != 0 )
        {
            Binary      += Explicit;
            Index       += 1 + Characters;
            HasExponent  = true;
        }
    }

    OutOfRange = false;
    Bits       = 0;

    if ( !HasExponent && ( Flags & Crt::ParseNeedExponent ) != 0 )
    {
        return 0;
    }

    if ( Significand == 0 )
    {
        return Index;
    }

    const ULONG Zeros = Crt::CountLeadingZeros64( Significand );

    Binary -= static_cast< LONG64 >( Zeros ) + 128;

    if ( Binary > 100000 )
    {
        Binary = 100000;
    }
    else if ( Binary < -100000 )
    {
        Binary = -100000;
    }

    Bits       = RoundToBinary( Significand << Zeros, Sticky ? 1 : 0, 0, Binary, Format );
    OutOfRange = Bits == 0 || Bits == InfinityBits( Format );

    return Index;
}

template< typename CharType >
static SIZE_T
ParseNumber(
    _In_reads_( Length ) const CharType* Text,
    _In_ SIZE_T Length,
    _In_ const Crt::Internal::BinaryFormat& Format,
    _In_ ULONG Flags,
    _Out_ ULONG64& Bits,
    _Out_ bool& OutOfRange
    )
{
    const ULONG64 SignBit  = 1ULL << ( Format.SignificandBits + ( Format.SignificandBits == 52 ? 11 : 8 ) );
    SIZE_T        Index    = 0;
    bool          Negative = false;

    Bits       = 0;
    OutOfRange = false;

    if ( Length != 0 && ( Text[ 0 ] == '-' || ( Text[ 0 ] == '+' && ( Flags & Crt::ParseNoPlusSign ) == 0 ) ) )
    {
        Negative = Text[ 0 ] == '-';
        Index    = 1;
    }

    const ULONG64 Sign = Negative ? SignBit : 0;

    if ( MatchWord( Text + Index, Length - Index, "inf" ) )
    {
        Bits   = InfinityBits( Format ) | Sign;
        Index += MatchWord( Text + Index, Length - Index, "infinity" ) ? 8 : 3;
        return Index;
    }

    if ( MatchWord( Text + Index, Length - Index, "nan" ) )
    {
        Bits   = InfinityBits( Format ) | ( 1ULL << ( Format.SignificandBits - 1 ) ) | Sign;
        Index += 3;

        if ( Index < Length && Text[ Index ] == '(' )
        {
            SIZE_T End = Index + 1;

            while ( End < Length && ( DigitValue( static_cast< ULONG >( Text[ End ] ) ) < 36 || Text[ End ] == '_' ) )
            {
                End++;
            }

            if ( End < Length && Text[ End ] == ')' )
            {
                Index = End + 1;
            }
        }

        return Index;
    }

    SIZE_T HexStart = 0;

    if ( ( Flags & Crt::ParseHexadecimal ) != 0 )
    {
        HexStart = Index;
    }
    else if (
        ( Flags & Crt::ParseNoHexadecimal ) == 0                 &&
        Index + 2 < Length                                       &&
        Text[ Index ] == '0'                                     &&
        ( Text[ Index + 1 ] == 'x' || Text[ Index + 1 ] == 'X' )
            )
    {
        HexStart = Index + 2;
    }

    if ( HexStart != 0 || ( Flags & Crt::ParseHexadecimal ) != 0 )
    {
        const bool Digit = HexStart < Length && DigitValue( static_cast< ULONG >( Text[ HexStart ] ) ) < 16;
        const bool Point = HexStart + 1 < Length &&
                           Text[ HexStart ] == '.' &&
                           DigitValue( static_cast< ULONG >( Text[ HexStart + 1 ] ) ) < 16;

        if ( Digit || Point )
        {
            const SIZE_T Used = ParseHexadecimal( Text, Length, HexStart, Flags, Format, Bits, OutOfRange );

            Bits |= Sign;
            return Used;
        }

        if ( ( Flags & Crt::ParseHexadecimal ) != 0 )
        {
            return 0;
        }
    }

    CHAR   Digits[ Crt::Internal::DecimalDigitCapacity ];
    SIZE_T Count    = 0;
    LONG64 Exponent = 0;
    bool   Sticky   = false;
    bool   AnyDigit = false;
    bool   Point    = false;

    for ( ; Index < Length; Index++ )
    {
        const ULONG Character = static_cast< ULONG >( Text[ Index ] );

        if ( Character == '.' && !Point )
        {
            Point = true;
            continue;
        }

        if ( !IsDigit( Character ) )
        {
            break;
        }

        AnyDigit = true;

        if ( Count == 0 && Character == '0' )
        {
            Exponent -= Point ? 1 : 0;
            continue;
        }

        if ( Count < Crt::Internal::DecimalDigitCapacity )
        {
            Digits[ Count++ ] = static_cast< CHAR >( Character );
        }
        else
        {
            Sticky = Sticky || Character != '0';
        }

        if ( !Point && Exponent < 0x40000000 )
        {
            Exponent++;
        }
    }

    if ( !AnyDigit )
    {
        return 0;
    }

    bool HasExponent = false;

    if (
        ( Flags & Crt::ParseNoExponent ) == 0            &&
        Index + 1 < Length                               &&
        ( Text[ Index ] == 'e' || Text[ Index ] == 'E' )
       )
    {
        LONG64       Explicit = 0;
        const SIZE_T Used     = ParseExponent( Text + Index + 1, Length - Index - 1, Explicit );

        if ( Used != 0 )
        {
            Exponent    += Explicit;
            Index       += 1 + Used;
            HasExponent  = true;
        }
    }

    if ( !HasExponent && ( Flags & Crt::ParseNeedExponent ) != 0 )
    {
        return 0;
    }

    Count = StripTrailingZeros( Digits, Count );
    Bits  = DecimalToBinary( Digits, Count, Exponent, Sticky, Format, OutOfRange ) | Sign;

    return Index;
}

SIZE_T
Crt::ParseDouble(
    _In_reads_( Length ) const CHAR* Text,
    _In_ SIZE_T Length,
    _Out_ double& Value,
    _Out_ bool& OutOfRange,
    _In_ ULONG Flags
    ) noexcept
{
    ULONG64      Bits = 0;
    const SIZE_T Used = ParseNumber( Text, Length, DoubleFormat, Flags, Bits, OutOfRange );

    Value = AsDouble( Bits );

    return Used;
}

SIZE_T
Crt::ParseDouble(
    _In_reads_( Length ) const WCHAR* Text,
    _In_ SIZE_T Length,
    _Out_ double& Value,
    _Out_ bool& OutOfRange,
    _In_ ULONG Flags
    ) noexcept
{
    ULONG64      Bits = 0;
    const SIZE_T Used = ParseNumber( Text, Length, DoubleFormat, Flags, Bits, OutOfRange );

    Value = AsDouble( Bits );

    return Used;
}

SIZE_T
Crt::ParseFloat(
    _In_reads_( Length ) const CHAR* Text,
    _In_ SIZE_T Length,
    _Out_ float& Value,
    _Out_ bool& OutOfRange,
    _In_ ULONG Flags
    ) noexcept
{
    ULONG64      Bits = 0;
    const SIZE_T Used = ParseNumber( Text, Length, FloatFormat, Flags, Bits, OutOfRange );

    Value = __builtin_bit_cast( float, static_cast< ULONG >( Bits ) );

    return Used;
}

SIZE_T
Crt::ParseFloat(
    _In_reads_( Length ) const WCHAR* Text,
    _In_ SIZE_T Length,
    _Out_ float& Value,
    _Out_ bool& OutOfRange,
    _In_ ULONG Flags
    ) noexcept
{
    ULONG64      Bits = 0;
    const SIZE_T Used = ParseNumber( Text, Length, FloatFormat, Flags, Bits, OutOfRange );

    Value = __builtin_bit_cast( float, static_cast< ULONG >( Bits ) );

    return Used;
}

template< typename CharType >
static SIZE_T
ParseIntegerText(
    _In_reads_( Length ) const CharType* Text,
    _In_ SIZE_T Length,
    _In_ ULONG Base,
    _In_ ULONG Flags,
    _Out_ ULONG64& Magnitude,
    _Out_ bool& Negative,
    _Out_ bool& Overflow
    )
{
    SIZE_T Index = 0;

    Magnitude = 0;
    Negative  = false;
    Overflow  = false;

    if ( Base == 1 || Base > 36 )
    {
        return 0;
    }

    if ( Length != 0 && ( Text[ 0 ] == '-' || ( Text[ 0 ] == '+' && ( Flags & Crt::ParseNoPlusSign ) == 0 ) ) )
    {
        Negative = Text[ 0 ] == '-';
        Index    = 1;
    }

    if (
        ( Flags & Crt::ParseNoPrefix ) == 0                          &&
        ( Base == 0 || Base == 16 )                                  &&
        Index + 2 < Length                                           &&
        Text[ Index ] == '0'                                         &&
        ( Text[ Index + 1 ] == 'x' || Text[ Index + 1 ] == 'X' )     &&
        DigitValue( static_cast< ULONG >( Text[ Index + 2 ] ) ) < 16
       )
    {
        Index += 2;
        Base   = 16;
    }
    else if ( Base == 0 )
    {
        Base = Index < Length && Text[ Index ] == '0' && ( Flags & Crt::ParseNoPrefix ) == 0 ? 8 : 10;
    }

    const SIZE_T  Start = Index;
    const ULONG64 Limit = ~0ULL / Base;

    for ( ; Index < Length; Index++ )
    {
        const ULONG Digit = DigitValue( static_cast< ULONG >( Text[ Index ] ) );

        if ( Digit >= Base )
        {
            break;
        }

        if ( Magnitude > Limit || ( Magnitude == Limit && Digit > ~0ULL - Limit * Base ) )
        {
            Overflow  = true;
            Magnitude = ~0ULL;
        }
        else if ( !Overflow )
        {
            Magnitude = Magnitude * Base + Digit;
        }
    }

    return Index == Start ? 0 : Index;
}

SIZE_T
Crt::ParseInteger(
    _In_reads_( Length ) const CHAR* Text,
    _In_ SIZE_T Length,
    _In_ ULONG Base,
    _Out_ ULONG64& Magnitude,
    _Out_ bool& Negative,
    _Out_ bool& Overflow,
    _In_ ULONG Flags
    ) noexcept
{
    return ParseIntegerText( Text, Length, Base, Flags, Magnitude, Negative, Overflow );
}

SIZE_T
Crt::ParseInteger(
    _In_reads_( Length ) const WCHAR* Text,
    _In_ SIZE_T Length,
    _In_ ULONG Base,
    _Out_ ULONG64& Magnitude,
    _Out_ bool& Negative,
    _Out_ bool& Overflow,
    _In_ ULONG Flags
    ) noexcept
{
    return ParseIntegerText( Text, Length, Base, Flags, Magnitude, Negative, Overflow );
}

static VOID
AddText(
    _Inout_ Crt::Internal::FloatText& Text,
    _In_reads_( Length ) const CHAR* Characters,
    _In_ SIZE_T Length
    )
{
    if ( Length != 0 )
    {
        Text.Pieces[ Text.PieceCount++ ]  = { Characters, Length, '\0' };
        Text.Length                      += Length;
    }
}

static VOID
AddFill(
    _Inout_ Crt::Internal::FloatText& Text,
    _In_ CHAR Fill,
    _In_ SIZE_T Length
    )
{
    if ( Length != 0 )
    {
        Text.Pieces[ Text.PieceCount++ ]  = { nullptr, Length, Fill };
        Text.Length                      += Length;
    }
}

static VOID
LayoutFixed(
    _Inout_ Crt::Internal::FloatText& Text,
    _In_ SIZE_T Count,
    _In_ INT Exponent,
    _In_ SIZE_T Fraction,
    _In_ bool Point
    )
{
    static constexpr CHAR Zero = '0';
    static constexpr CHAR Dot  = '.';

    if ( Count == 0 || Exponent <= 0 )
    {
        AddText( Text, &Zero, 1 );
    }
    else
    {
        const SIZE_T Integer = static_cast< SIZE_T >( Exponent );

        AddText( Text, Text.Digits, Count < Integer ? Count : Integer );
        AddFill( Text, '0', Count < Integer ? Integer - Count : 0 );
    }

    if ( Fraction != 0 || Point )
    {
        AddText( Text, &Dot, 1 );
    }

    if ( Fraction == 0 )
    {
        return;
    }

    SIZE_T Written = 0;

    if ( Count != 0 && Exponent < 0 )
    {
        const SIZE_T Leading = static_cast< SIZE_T >( -static_cast< LONG64 >( Exponent ) );

        Written = Leading < Fraction ? Leading : Fraction;
        AddFill( Text, '0', Written );
    }

    const SIZE_T First = Exponent > 0 ? static_cast< SIZE_T >( Exponent ) : 0;

    if ( Count > First && Written < Fraction )
    {
        const SIZE_T Available = Count - First;
        const SIZE_T Room      = Fraction - Written;
        const SIZE_T Taken     = Available < Room ? Available : Room;

        AddText( Text, Text.Digits + First, Taken );
        Written += Taken;
    }

    AddFill( Text, '0', Fraction - Written );
}

static VOID
LayoutScientific(
    _Inout_ Crt::Internal::FloatText& Text,
    _In_ SIZE_T Count,
    _In_ INT Exponent,
    _In_ SIZE_T Fraction,
    _In_ bool Point,
    _In_ bool Uppercase
    )
{
    static constexpr CHAR Zero = '0';
    static constexpr CHAR Dot  = '.';

    if ( Count == 0 )
    {
        AddText( Text, &Zero, 1 );
    }
    else
    {
        AddText( Text, Text.Digits, 1 );
    }

    if ( Fraction != 0 || Point )
    {
        AddText( Text, &Dot, 1 );
    }

    const SIZE_T Available = Count > 1 ? Count - 1 : 0;
    const SIZE_T Taken     = Available < Fraction ? Available : Fraction;

    AddText( Text, Text.Digits + 1, Taken );
    AddFill( Text, '0', Fraction - Taken );

    LONG   Power  = Count == 0 ? 0 : Exponent - 1;
    SIZE_T Length = 0;

    Text.Exponent[ Length++ ] = Uppercase ? 'E' : 'e';
    Text.Exponent[ Length++ ] = Power < 0 ? '-' : '+';

    if ( Power < 0 )
    {
        Power = -Power;
    }

    if ( Power >= 100 )
    {
        Text.Exponent[ Length++ ] = static_cast< CHAR >( '0' + Power / 100 );
    }

    Text.Exponent[ Length++ ] = static_cast< CHAR >( '0' + Power / 10 % 10 );
    Text.Exponent[ Length++ ] = static_cast< CHAR >( '0' + Power % 10 );

    AddText( Text, Text.Exponent, Length );
}

static VOID
LayoutHexadecimal(
    _Inout_ Crt::Internal::FloatText& Text,
    _In_ ULONG Leading,
    _In_ ULONG64 Fraction,
    _In_ ULONG Count,
    _In_ LONG Power,
    _In_ INT Precision,
    _In_ ULONG Flags,
    _In_ bool Uppercase
    )
{
    PCSTR  Alphabet = Uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
    SIZE_T Shown    = Count;
    SIZE_T Padding  = 0;

    if ( Precision >= 0 && static_cast< ULONG >( Precision ) < Count )
    {
        const ULONG   Shift     = 4 * ( Count - static_cast< ULONG >( Precision ) );
        const ULONG64 Remainder = Fraction & ( ( 1ULL << Shift ) - 1 );
        const ULONG64 Half      = 1ULL << ( Shift - 1 );

        Fraction >>= Shift;

        if ( Remainder > Half || ( Remainder == Half && ( ( Precision == 0 ? Leading : Fraction ) & 1 ) != 0 ) )
        {
            Fraction++;

            if ( ( Fraction >> ( 4 * Precision ) ) != 0 )
            {
                Fraction = 0;
                Leading++;
            }
        }

        Fraction <<= Shift;
        Shown      = static_cast< SIZE_T >( Precision );
    }
    else if ( Precision < 0 )
    {
        while ( Shown != 0 && ( ( Fraction >> ( 4 * ( Count - Shown ) ) ) & 0xF ) == 0 )
        {
            Shown--;
        }
    }
    else
    {
        Padding = static_cast< SIZE_T >( Precision ) - Count;
    }

    if ( ( Flags & Crt::Internal::FloatNoHexPrefix ) == 0 )
    {
        AddText( Text, Uppercase ? "0X" : "0x", 2 );
        Text.PrefixCount++;
    }

    Text.Digits[ 0 ] = Alphabet[ Leading ];
    Text.Digits[ 1 ] = '.';

    for ( ULONG Index = 0; Index < Count; Index++ )
    {
        Text.Digits[ 2 + Index ] = Alphabet[ ( Fraction >> ( 4 * ( Count - 1 - Index ) ) ) & 0xF ];
    }

    AddText( Text, Text.Digits, 1 );

    if ( Shown != 0 || Padding != 0 || ( Flags & Crt::Internal::FloatAlternate ) != 0 )
    {
        AddText( Text, Text.Digits + 1, 1 );
    }

    AddText( Text, Text.Digits + 2, Shown );
    AddFill( Text, '0', Padding );

    SIZE_T Length = 0;

    Text.Exponent[ Length++ ] = Uppercase ? 'P' : 'p';
    Text.Exponent[ Length++ ] = Power < 0 ? '-' : '+';

    CHAR         Buffer[ 8 ];
    const SIZE_T Written = WriteDecimalBackward( static_cast< ULONG64 >( Power < 0 ? -Power : Power ), Buffer + 8 );

    memcpy( Text.Exponent + Length, Buffer + 8 - Written, Written );
    AddText( Text, Text.Exponent, Length + Written );
}

static SIZE_T
FractionDigits(
    _In_ SIZE_T Count,
    _In_ INT Exponent
    )
{
    const LONG64 Needed = static_cast< LONG64 >( Count ) - Exponent;

    return Count != 0 && Needed > 0 ? static_cast< SIZE_T >( Needed ) : 0;
}

static ULONG64
RoundShifted(
    _In_reads_( 3 ) const ULONG64* W,
    _In_ ULONG Shift,
    _Out_ ULONG64& Truncated
    )
{
    const ULONG Half = Shift - 1;
    const ULONG Word = Half / 64;
    const ULONG Bit  = Half % 64;

    Truncated = Shift >= 128 ? W[ 2 ] >> ( Shift - 128 ) : ( W[ 1 ] >> ( Shift - 64 ) ) | ( W[ 2 ] << ( 128 - Shift ) );

    const bool Round  = ( ( W[ Word ] >> Bit ) & 1 ) != 0;
    const bool Sticky = ( W[ Word ] & ( ( 1ULL << Bit ) - 1 ) ) != 0 || W[ 0 ] != 0 || ( Word == 2 && W[ 1 ] != 0 );

    return Truncated + ( Round && ( Sticky || ( Truncated & 1 ) != 0 ) ? 1 : 0 );
}

static bool
RoundScaled(
    _In_ double Magnitude,
    _In_ LONG Scale,
    _Out_ ULONG64& Rounded,
    _Out_ ULONG64& Truncated
    )
{
    const ULONG64 Bits        = AsBits( Magnitude );
    const ULONG   Field       = static_cast< ULONG >( Bits >> 52 ) & 0x7FF;
    ULONG64       Significand = Bits & ( ( 1ULL << 52 ) - 1 );
    LONG          Binary      = -1074;

    Rounded   = 0;
    Truncated = 0;

    if ( Field != 0 )
    {
        Significand |= 1ULL << 52;
        Binary       = static_cast< LONG >( Field ) - 1075;
    }

    if ( Scale < Crt::Tables::PowerOfFiveMinimum || Scale > Crt::Tables::PowerOfFiveMaximum )
    {
        return false;
    }

    const ULONG64* Five       = Crt::Tables::PowersOfFive[ Scale - Crt::Tables::PowerOfFiveMinimum ];
    ULONG64        LowHigh    = 0;
    ULONG64        HighHigh   = 0;
    const ULONG64  LowLow     = Crt::MultiplyFull( Significand, Five[ 1 ], LowHigh );
    const ULONG64  HighLow    = Crt::MultiplyFull( Significand, Five[ 0 ], HighHigh );
    const ULONG64  Middle     = LowHigh + HighLow;
    const ULONG64  Lower[ 3 ] = { LowLow, Middle, HighHigh + ( Middle < LowHigh ? 1 : 0 ) };
    const LONG64   Shift      = 127 - Binary - ( ( static_cast< LONG64 >( Scale ) * 217706 ) >> 16 );

    if ( Shift < 65 || Shift > 191 || ( Shift < 128 && ( Lower[ 2 ] >> ( Shift - 64 ) ) != 0 ) )
    {
        return false;
    }

    Rounded = RoundShifted( Lower, static_cast< ULONG >( Shift ), Truncated );

    if ( Truncated >= ( 1ULL << 62 ) )
    {
        return false;
    }

    if ( Scale >= 0 && Scale <= 55 )
    {
        return true;
    }

    const ULONG64 UpperLow    = Lower[ 0 ] + Significand;
    const ULONG64 UpperMiddle = Lower[ 1 ] + ( UpperLow < Lower[ 0 ] ? 1 : 0 );
    const ULONG64 Upper[ 3 ]  = { UpperLow, UpperMiddle, Lower[ 2 ] + ( UpperMiddle < Lower[ 1 ] ? 1 : 0 ) };
    ULONG64       Ignored     = 0;

    return RoundShifted( Upper, static_cast< ULONG >( Shift ), Ignored ) == Rounded;
}

static LONG64
FastDecimal(
    _In_ double Magnitude,
    _In_ LONG64 Fraction,
    _In_ LONG64 Significant,
    _Out_writes_( 20 ) PSTR Digits,
    _Out_ INT& Exponent
    )
{
    CHAR    Buffer[ 24 ];
    ULONG64 Rounded   = 0;
    ULONG64 Truncated = 0;
    LONG64  Power     = 0;

    Exponent = 0;

    if ( Fraction >= 0 )
    {
        if ( Fraction > 300 || !RoundScaled( Magnitude, static_cast< LONG >( Fraction ), Rounded, Truncated ) )
        {
            return -1;
        }

        if ( Rounded == 0 )
        {
            return 0;
        }

        Power = -Fraction;
    }
    else
    {
        static constexpr ULONG64 Limits[] = {
            1ULL,
            10ULL,
            100ULL,
            1000ULL,
            10000ULL,
            100000ULL,
            1000000ULL,
            10000000ULL,
            100000000ULL,
            1000000000ULL,
            10000000000ULL,
            100000000000ULL,
            1000000000000ULL,
            10000000000000ULL,
            100000000000000ULL,
            1000000000000000ULL,
            10000000000000000ULL,
            100000000000000000ULL
        };

        const ULONG64 Bits = AsBits( Magnitude );
        LONG          Top  = static_cast< LONG >( ( Bits >> 52 ) & 0x7FF ) - 1023;

        if ( ( Bits >> 52 ) == 0 )
        {
            Top = -1011 - static_cast< LONG >( Crt::CountLeadingZeros64( Bits ) );
        }

        LONG64 Decimal = ( static_cast< LONG64 >( Top ) * 1262611 ) >> 22;
        bool   Found   = false;

        for ( ULONG Attempt = 0; Attempt < 2 && !Found; Attempt++ )
        {
            if ( !RoundScaled( Magnitude, static_cast< LONG >( Significant - 1 - Decimal ), Rounded, Truncated ) )
            {
                return -1;
            }

            if ( Truncated >= Limits[ Significant ] )
            {
                Decimal++;
                continue;
            }

            if ( Rounded == Limits[ Significant ] )
            {
                Rounded = Limits[ Significant - 1 ];
                Decimal++;
            }

            Found = true;
        }

        if ( !Found )
        {
            return -1;
        }

        Power = Decimal + 1 - Significant;
    }

    const SIZE_T Count = WriteDecimalBackward( Rounded, Buffer + sizeof( Buffer ) );
    const SIZE_T Kept  = StripTrailingZeros( Buffer + sizeof( Buffer ) - Count, Count );

    memcpy( Digits, Buffer + sizeof( Buffer ) - Count, Kept );
    Exponent = static_cast< INT >( static_cast< LONG64 >( Count ) + Power );

    return static_cast< LONG64 >( Kept );
}

VOID
Crt::Internal::FormatFloat(
    _In_ double Value,
    _In_ CHAR Conversion,
    _In_ INT Precision,
    _In_ ULONG Flags,
    _Out_ FloatText& Text
    ) noexcept
{
    const ULONG64 Bits      = AsBits( Value );
    const bool    Uppercase = Conversion >= 'A' && Conversion <= 'Z';
    const CHAR    Lower     = static_cast< CHAR >( Uppercase ? Conversion | 0x20 : Conversion );
    const bool    Shortest  = ( Flags & FloatShortest ) != 0;
    const bool    Alternate = ( Flags & FloatAlternate ) != 0;

    Text.PieceCount  = 0;
    Text.PrefixCount = 0;
    Text.Length      = 0;
    Text.Finite      = ( Bits & 0x7FF0000000000000ULL ) != 0x7FF0000000000000ULL;
    Text.Sign        = '\0';

    if ( ( Bits >> 63 ) != 0 )
    {
        Text.Sign = '-';
    }
    else if ( ( Flags & FloatForceSign ) != 0 )
    {
        Text.Sign = '+';
    }
    else if ( ( Flags & FloatSpaceSign ) != 0 )
    {
        Text.Sign = ' ';
    }

    if ( Text.Sign != '\0' )
    {
        AddText( Text, &Text.Sign, 1 );
        Text.PrefixCount = 1;
    }

    if ( !Text.Finite )
    {
        const bool NotNumber = ( Bits & ( ( 1ULL << 52 ) - 1 ) ) != 0;

        if ( NotNumber )
        {
            AddText( Text, Uppercase ? "NAN" : "nan", 3 );
        }
        else
        {
            AddText( Text, Uppercase ? "INF" : "inf", 3 );
        }

        return;
    }

    if ( Lower == 'a' )
    {
        const INT HexPrecision = Shortest ? -1 : Precision;

        if ( ( Flags & FloatSingle ) != 0 )
        {
            const ULONG Single = __builtin_bit_cast( ULONG, static_cast< float >( Value ) );
            const ULONG Field  = ( Single >> 23 ) & 0xFF;
            const ULONG Digits = Single & 0x7FFFFF;
            LONG        Power  = static_cast< LONG >( Field ) - 127;
            ULONG       Lead   = 1;

            if ( Field == 0 )
            {
                Power = Digits != 0 ? -126 : 0;
                Lead  = 0;
            }

            LayoutHexadecimal(
                Text,
                Lead,
                static_cast< ULONG64 >( Digits ) << 1,
                6,
                Power,
                HexPrecision,
                Flags,
                Uppercase
            );
            return;
        }

        const ULONG   Field  = static_cast< ULONG >( Bits >> 52 ) & 0x7FF;
        const ULONG64 Digits = Bits & ( ( 1ULL << 52 ) - 1 );
        LONG          Power  = static_cast< LONG >( Field ) - 1023;
        ULONG         Lead   = 1;

        if ( Field == 0 )
        {
            Power = Digits != 0 ? -1022 : 0;
            Lead  = 0;
        }

        LayoutHexadecimal( Text, Lead, Digits, 13, Power, HexPrecision, Flags, Uppercase );
        return;
    }

    const double Magnitude = AsDouble( Bits & ~( 1ULL << 63 ) );
    SIZE_T       Count     = 0;
    INT          Exponent  = 0;

    if ( Magnitude != 0.0 )
    {
        if ( !Shortest )
        {
            LONG64 Fast = -1;

            if ( Lower == 'f' )
            {
                Fast = FastDecimal( Magnitude, Precision < 0 ? 6 : Precision, 0, Text.Digits, Exponent );
            }
            else if ( Lower == 'e' && Precision < 17 )
            {
                Fast = FastDecimal( Magnitude, -1, Precision < 0 ? 7 : Precision + 1, Text.Digits, Exponent );
            }
            else if ( Lower == 'g' && Precision <= 17 )
            {
                const LONG64 Wanted = Precision < 0 ? 6 : Precision;

                Fast = FastDecimal( Magnitude, -1, Wanted == 0 ? 1 : Wanted, Text.Digits, Exponent );
            }

            Count = Fast >= 0 ? static_cast< SIZE_T >( Fast ) : ExactDecimal( Magnitude, Text.Digits, Exponent );
        }
        else if ( ( Flags & FloatSingle ) != 0 )
        {
            Count = ShortestDecimal( static_cast< float >( Magnitude ), Text.Digits, Exponent );
        }
        else
        {
            Count = ShortestDecimal( Magnitude, Text.Digits, Exponent );
        }
    }

    const INT Scientific = Count == 0 ? 0 : Exponent - 1;

    if ( Shortest )
    {
        const SIZE_T FixedFraction = FractionDigits( Count, Exponent );
        const SIZE_T Fraction      = Count > 1 ? Count - 1 : 0;
        bool         Fixed         = Lower == 'f';

        if ( Lower == 'g' )
        {
            Fixed = Scientific >= -4 && Scientific < 6;
        }
        else if ( Lower != 'f' && Lower != 'e' )
        {
            const SIZE_T Integer        = Exponent > 0 ? static_cast< SIZE_T >( Exponent ) : 1;
            const SIZE_T FixedLength    = Integer + ( FixedFraction != 0 ? 1 + FixedFraction : 0 );
            const LONG   Power          = Scientific < 0 ? -Scientific : Scientific;
            const SIZE_T ExponentLength = Power >= 100 ? 5 : 4;
            const SIZE_T SciLength      = 1 + ( Fraction != 0 ? 1 + Fraction : 0 ) + ExponentLength;

            Fixed = FixedLength <= SciLength;
        }

        if ( Fixed && Exponent > static_cast< LONG64 >( Count ) )
        {
            Count = ExactDecimal( Magnitude, Text.Digits, Exponent );
        }

        if ( Fixed )
        {
            LayoutFixed( Text, Count, Exponent, FixedFraction, Alternate );
        }
        else
        {
            LayoutScientific( Text, Count, Exponent, Fraction, Alternate, Uppercase );
        }

        return;
    }

    if ( Lower == 'f' )
    {
        const SIZE_T Fraction = Precision < 0 ? 6 : static_cast< SIZE_T >( Precision );

        Count = RoundDecimal(
            Text.Digits,
            Count,
            static_cast< LONG64 >( Exponent ) + static_cast< LONG64 >( Fraction ),
            Exponent
        );
        LayoutFixed( Text, Count, Exponent, Fraction, Alternate );
        return;
    }

    if ( Lower == 'e' )
    {
        const SIZE_T Fraction = Precision < 0 ? 6 : static_cast< SIZE_T >( Precision );

        Count = RoundDecimal( Text.Digits, Count, static_cast< LONG64 >( Fraction ) + 1, Exponent );
        LayoutScientific( Text, Count, Exponent, Fraction, Alternate, Uppercase );
        return;
    }

    LONG64 Significant = Precision < 0 ? 6 : Precision;

    if ( Significant == 0 )
    {
        Significant = 1;
    }

    Count = RoundDecimal( Text.Digits, Count, Significant, Exponent );

    const LONG64 Power = Count == 0 ? 0 : static_cast< LONG64 >( Exponent ) - 1;

    if ( Significant > Power && Power >= -4 )
    {
        SIZE_T Fraction = static_cast< SIZE_T >( Significant - 1 - Power );

        if ( !Alternate )
        {
            const SIZE_T Used = FractionDigits( Count, Exponent );

            Fraction = Used < Fraction ? Used : Fraction;
        }

        LayoutFixed( Text, Count, Exponent, Fraction, Alternate );
    }
    else
    {
        SIZE_T Fraction = static_cast< SIZE_T >( Significant - 1 );

        if ( !Alternate )
        {
            const SIZE_T Used = Count > 1 ? Count - 1 : 0;

            Fraction = Used < Fraction ? Used : Fraction;
        }

        LayoutScientific( Text, Count, Exponent, Fraction, Alternate, Uppercase );
    }
}
