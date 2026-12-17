#include "Crt/Text/Format.h"
#include "Crt/Text/Number.h"
#include "Crt/Text/String.h"

static constexpr ULONG ReplacementCharacter = 0xFFFD;

template< typename CharType >
static VOID
Put(
    _Inout_ Crt::Internal::FormatSink< CharType >& Sink,
    _In_ ULONG Character
    )
{
    if ( Sink.Length < Sink.Capacity )
    {
        Sink.Buffer[ Sink.Length ] = static_cast< CharType >( Character );
    }

    Sink.Length++;
}

template< typename CharType >
static VOID
PutRepeated(
    _Inout_ Crt::Internal::FormatSink< CharType >& Sink,
    _In_ ULONG Character,
    _In_ SIZE_T Count
    )
{
    const SIZE_T Room    = Sink.Capacity > Sink.Length ? Sink.Capacity - Sink.Length : 0;
    const SIZE_T Written = Count < Room ? Count : Room;

    for ( SIZE_T Index = 0; Index < Written; Index++ )
    {
        Sink.Buffer[ Sink.Length + Index ] = static_cast< CharType >( Character );
    }

    Sink.Length += Count;
}

template< typename CharType >
static INT
ParseDecimal(
    _Inout_ const CharType** Cursor
    )
{
    constexpr INT Maximum = 0x7FFFFFFF;

    INT Value = 0;

    while ( **Cursor >= '0' && **Cursor <= '9' )
    {
        const INT Digit = static_cast< INT >( **Cursor - '0' );

        Value    = Value > ( Maximum - Digit ) / 10 ? Maximum : Value * 10 + Digit;
        *Cursor += 1;
    }

    return Value;
}

template< typename CharType >
static const CharType*
ParseSpecification(
    _In_z_ const CharType* Cursor,
    _Inout_ va_list* Arguments,
    _Out_ Crt::FormatSpecification* Specification
    )
{
    *Specification           = {};
    Specification->Precision = -1;

    for ( ;; )
    {
        if ( *Cursor == '-' )
        {
            Specification->LeftAlign = TRUE;
        }
        else if ( *Cursor == '0' )
        {
            Specification->ZeroPad = TRUE;
        }
        else if ( *Cursor == '+' )
        {
            Specification->ForceSign = TRUE;
        }
        else if ( *Cursor == ' ' )
        {
            Specification->SpaceSign = TRUE;
        }
        else if ( *Cursor == '#' )
        {
            Specification->Alternate = TRUE;
        }
        else
        {
            break;
        }

        Cursor++;
    }

    if ( *Cursor == '*' )
    {
        Specification->Width = va_arg( *Arguments, INT );

        if ( Specification->Width < 0 )
        {
            Specification->LeftAlign = TRUE;
            Specification->Width     = Specification->Width == -0x7FFFFFFF - 1 ? 0x7FFFFFFF : -Specification->Width;
        }

        Cursor++;
    }
    else
    {
        Specification->Width = ParseDecimal( &Cursor );
    }

    if ( *Cursor == '.' )
    {
        Cursor++;

        if ( *Cursor == '*' )
        {
            Specification->Precision = va_arg( *Arguments, INT );
            Cursor++;

            if ( Specification->Precision < 0 )
            {
                Specification->Precision = -1;
            }
        }
        else
        {
            Specification->Precision = ParseDecimal( &Cursor );
        }
    }

    if ( Cursor[ 0 ] == 'h' && Cursor[ 1 ] == 'h' )
    {
        Specification->Length  = Crt::FormatLength::Char;
        Cursor                += 2;
    }
    else if ( Cursor[ 0 ] == 'h' )
    {
        Specification->Length = Crt::FormatLength::Short;
        Cursor++;
    }
    else if ( Cursor[ 0 ] == 'l' && Cursor[ 1 ] == 'l' )
    {
        Specification->Length  = Crt::FormatLength::LongLong;
        Cursor                += 2;
    }
    else if ( Cursor[ 0 ] == 'l' || Cursor[ 0 ] == 'w' )
    {
        Specification->Length = Crt::FormatLength::Long;
        Cursor++;
    }
    else if ( Cursor[ 0 ] == 'I' && Cursor[ 1 ] == '6' && Cursor[ 2 ] == '4' )
    {
        Specification->Length  = Crt::FormatLength::LongLong;
        Cursor                += 3;
    }
    else if ( Cursor[ 0 ] == 'I' && Cursor[ 1 ] == '3' && Cursor[ 2 ] == '2' )
    {
        Specification->Length  = Crt::FormatLength::Long;
        Cursor                += 3;
    }
    else if ( Cursor[ 0 ] == 'j' )
    {
        Specification->Length = Crt::FormatLength::LongLong;
        Cursor++;
    }
    else if ( Cursor[ 0 ] == 'z' || Cursor[ 0 ] == 't' || Cursor[ 0 ] == 'I' )
    {
        Specification->Length = Crt::FormatLength::Size;
        Cursor++;
    }
    else if ( Cursor[ 0 ] == 'L' )
    {
        Cursor++;
    }

    Specification->Conversion = static_cast< ULONG >( *Cursor ) < 0x80 ? static_cast< CHAR >( *Cursor ) : '?';

    return *Cursor != '\0' ? Cursor + 1 : Cursor;
}

static LONG64
ReadSigned(
    _Inout_ va_list* Arguments,
    _In_ Crt::FormatLength Length
    )
{
    switch ( Length )
    {
        case Crt::FormatLength::Char:
            return static_cast< INT8 >( va_arg( *Arguments, INT ) );

        case Crt::FormatLength::Short:
            return static_cast< SHORT >( va_arg( *Arguments, INT ) );

        case Crt::FormatLength::Long:
            return va_arg( *Arguments, LONG );

        case Crt::FormatLength::LongLong:
            return va_arg( *Arguments, LONG64 );

        case Crt::FormatLength::Size:
            return va_arg( *Arguments, SSIZE_T );

        default:
            return va_arg( *Arguments, INT );
    }
}

static ULONG64
ReadUnsigned(
    _Inout_ va_list* Arguments,
    _In_ Crt::FormatLength Length
    )
{
    switch ( Length )
    {
        case Crt::FormatLength::Char:
            return static_cast< UINT8 >( va_arg( *Arguments, ULONG ) );

        case Crt::FormatLength::Short:
            return static_cast< USHORT >( va_arg( *Arguments, ULONG ) );

        case Crt::FormatLength::Long:
            return va_arg( *Arguments, ULONG );

        case Crt::FormatLength::LongLong:
            return va_arg( *Arguments, ULONG64 );

        case Crt::FormatLength::Size:
            return va_arg( *Arguments, SIZE_T );

        default:
            return va_arg( *Arguments, ULONG );
    }
}

template< typename CharType >
static VOID
WriteInteger(
    _Inout_ Crt::Internal::FormatSink< CharType >& Sink,
    _In_ const Crt::FormatSpecification* Specification,
    _In_ ULONG64 Magnitude,
    _In_ BOOLEAN Negative,
    _In_ ULONG Base,
    _In_ BOOLEAN Uppercase
    )
{
    PCSTR  Alphabet     = Uppercase != FALSE ? "0123456789ABCDEF" : "0123456789abcdef";
    CHAR   Digits[ 64 ] = {};
    SIZE_T DigitCount   = 0;
    CHAR   Prefix[ 3 ]  = {};
    SIZE_T PrefixLength = 0;

    if ( Magnitude != 0 || Specification->Precision != 0 )
    {
        ULONG64 Remaining = Magnitude;

        do
        {
            Digits[ DigitCount ]  = Alphabet[ Remaining % Base ];
            DigitCount           += 1;
            Remaining            /= Base;
        } while ( Remaining != 0 );
    }

    if ( Negative != FALSE )
    {
        Prefix[ PrefixLength++ ] = '-';
    }
    else if ( Specification->ForceSign != FALSE )
    {
        Prefix[ PrefixLength++ ] = '+';
    }
    else if ( Specification->SpaceSign != FALSE )
    {
        Prefix[ PrefixLength++ ] = ' ';
    }

    if ( Specification->Alternate != FALSE && Base == 16 && Magnitude != 0 )
    {
        Prefix[ PrefixLength++ ] = '0';
        Prefix[ PrefixLength++ ] = Uppercase != FALSE ? 'X' : 'x';
    }

    SIZE_T MinimumDigits = Specification->Precision >= 0 ? static_cast< SIZE_T >( Specification->Precision ) : 1;

    if ( Specification->Alternate != FALSE && Base == 8 && MinimumDigits <= DigitCount && Magnitude != 0 )
    {
        MinimumDigits = DigitCount + 1;
    }

    if ( Specification->Alternate != FALSE && Base == 8 && DigitCount == 0 )
    {
        MinimumDigits = 1;
    }

    SIZE_T       ZeroCount     = MinimumDigits > DigitCount ? MinimumDigits - DigitCount : 0;
    const SIZE_T ContentLength = PrefixLength + ZeroCount + DigitCount;
    const SIZE_T Width         = static_cast< SIZE_T >( Specification->Width );
    SIZE_T       PadCount      = Width > ContentLength ? Width - ContentLength : 0;

    if ( Specification->LeftAlign == FALSE && Specification->ZeroPad != FALSE && Specification->Precision < 0 )
    {
        ZeroCount += PadCount;
        PadCount   = 0;
    }

    if ( Specification->LeftAlign == FALSE )
    {
        PutRepeated( Sink, ' ', PadCount );
    }

    for ( SIZE_T Index = 0; Index < PrefixLength; Index++ )
    {
        Put( Sink, static_cast< UCHAR >( Prefix[ Index ] ) );
    }

    PutRepeated( Sink, '0', ZeroCount );

    while ( DigitCount != 0 )
    {
        DigitCount--;
        Put( Sink, static_cast< UCHAR >( Digits[ DigitCount ] ) );
    }

    if ( Specification->LeftAlign != FALSE )
    {
        PutRepeated( Sink, ' ', PadCount );
    }
}

#if defined( CRT_ABI_MSVC )
#pragma section( ".CRT$XFA", long, read )
#pragma section( ".CRT$XFZ", long, read )

__declspec( allocate( ".CRT$XFA" ) ) static Crt::Internal::FloatFormatRoutine FloatFormattersBegin[] = { nullptr };
__declspec( allocate( ".CRT$XFZ" ) ) static Crt::Internal::FloatFormatRoutine FloatFormattersEnd[]   = { nullptr };
#endif

static Crt::Internal::FloatFormatRoutine
FindFloatFormatter(
    VOID
    )
{
#if defined( CRT_ABI_MSVC )
    for ( const Crt::Internal::FloatFormatRoutine* Entry = FloatFormattersBegin; Entry < FloatFormattersEnd; Entry++ )
    {
        if ( *Entry != nullptr )
        {
            return *Entry;
        }
    }

    return nullptr;
#else
    return CrtFormatFloatBits;
#endif
}

template< typename CharType >
static VOID
WriteFloat(
    _Inout_ Crt::Internal::FormatSink< CharType >& Sink,
    _In_ const Crt::FormatSpecification* Specification,
    _In_ ULONG64 Bits,
    _In_ Crt::Internal::FloatFormatRoutine Formatter
    )
{
    Crt::Internal::FloatText Text;
    ULONG                    Flags = 0;

    if ( Specification->Alternate != FALSE )
    {
        Flags |= Crt::Internal::FloatAlternate;
    }

    if ( Specification->ForceSign != FALSE )
    {
        Flags |= Crt::Internal::FloatForceSign;
    }
    else if ( Specification->SpaceSign != FALSE )
    {
        Flags |= Crt::Internal::FloatSpaceSign;
    }

    Formatter( Bits, Specification->Conversion, Specification->Precision, Flags, Text );

    const SIZE_T Width    = static_cast< SIZE_T >( Specification->Width );
    const SIZE_T PadCount = Width > Text.Length ? Width - Text.Length : 0;
    const bool   ZeroFill = Specification->LeftAlign == FALSE && Specification->ZeroPad != FALSE && Text.Finite;

    if ( Specification->LeftAlign == FALSE && !ZeroFill )
    {
        PutRepeated( Sink, ' ', PadCount );
    }

    for ( ULONG Index = 0; Index < Text.PieceCount; Index++ )
    {
        if ( Index == Text.PrefixCount && ZeroFill )
        {
            PutRepeated( Sink, '0', PadCount );
        }

        const Crt::Internal::FloatPiece& Piece = Text.Pieces[ Index ];

        if ( Piece.Text == nullptr )
        {
            PutRepeated( Sink, static_cast< UCHAR >( Piece.Fill ), Piece.Length );
            continue;
        }

        for ( SIZE_T Offset = 0; Offset < Piece.Length; Offset++ )
        {
            Put( Sink, static_cast< UCHAR >( Piece.Text[ Offset ] ) );
        }
    }

    if ( Specification->LeftAlign != FALSE )
    {
        PutRepeated( Sink, ' ', PadCount );
    }
}

static ULONG
DecodeCodePoint(
    _Inout_ PCWSTR* Cursor
    )
{
    const ULONG Unit  = **Cursor;
    *Cursor          += 1;

    if ( Unit >= 0xD800 && Unit <= 0xDBFF )
    {
        const ULONG Next = **Cursor;

        if ( Next >= 0xDC00 && Next <= 0xDFFF )
        {
            *Cursor += 1;
            return 0x10000 + ( ( Unit - 0xD800 ) << 10 ) + ( Next - 0xDC00 );
        }

        return ReplacementCharacter;
    }

    if ( Unit >= 0xDC00 && Unit <= 0xDFFF )
    {
        return ReplacementCharacter;
    }

    return Unit;
}

static ULONG
DecodeCodePoint(
    _Inout_ PCSTR* Cursor
    )
{
    const ULONG Lead  = static_cast< UCHAR >( **Cursor );
    *Cursor          += 1;

    if ( Lead < 0x80 )
    {
        return Lead;
    }

    ULONG Count   = 0;
    ULONG Minimum = 0;
    ULONG Value   = 0;

    if ( Lead >= 0xC2 && Lead <= 0xDF )
    {
        Count   = 1;
        Minimum = 0x80;
        Value   = Lead & 0x1F;
    }
    else if ( Lead >= 0xE0 && Lead <= 0xEF )
    {
        Count   = 2;
        Minimum = 0x800;
        Value   = Lead & 0x0F;
    }
    else if ( Lead >= 0xF0 && Lead <= 0xF4 )
    {
        Count   = 3;
        Minimum = 0x10000;
        Value   = Lead & 0x07;
    }
    else
    {
        return ReplacementCharacter;
    }

    for ( ULONG Index = 0; Index < Count; Index++ )
    {
        const ULONG Next = static_cast< UCHAR >( ( *Cursor )[ Index ] );

        if ( ( Next & 0xC0 ) != 0x80 )
        {
            return ReplacementCharacter;
        }

        Value = ( Value << 6 ) | ( Next & 0x3F );
    }

    if ( Value < Minimum || Value > 0x10FFFF || ( Value >= 0xD800 && Value <= 0xDFFF ) )
    {
        return ReplacementCharacter;
    }

    *Cursor += Count;

    return Value;
}

static ULONG
EncodeCodePoint(
    _In_ ULONG CodePoint,
    _Out_writes_( 4 ) PSTR Units
    )
{
    if ( CodePoint < 0x80 )
    {
        Units[ 0 ] = static_cast< CHAR >( CodePoint );
        return 1;
    }

    if ( CodePoint < 0x800 )
    {
        Units[ 0 ] = static_cast< CHAR >( 0xC0 | ( CodePoint >> 6 ) );
        Units[ 1 ] = static_cast< CHAR >( 0x80 | ( CodePoint & 0x3F ) );
        return 2;
    }

    if ( CodePoint < 0x10000 )
    {
        Units[ 0 ] = static_cast< CHAR >( 0xE0 | ( CodePoint >> 12 ) );
        Units[ 1 ] = static_cast< CHAR >( 0x80 | ( ( CodePoint >> 6 ) & 0x3F ) );
        Units[ 2 ] = static_cast< CHAR >( 0x80 | ( CodePoint & 0x3F ) );
        return 3;
    }

    Units[ 0 ] = static_cast< CHAR >( 0xF0 | ( CodePoint >> 18 ) );
    Units[ 1 ] = static_cast< CHAR >( 0x80 | ( ( CodePoint >> 12 ) & 0x3F ) );
    Units[ 2 ] = static_cast< CHAR >( 0x80 | ( ( CodePoint >> 6 ) & 0x3F ) );
    Units[ 3 ] = static_cast< CHAR >( 0x80 | ( CodePoint & 0x3F ) );
    return 4;
}

static ULONG
EncodeCodePoint(
    _In_ ULONG CodePoint,
    _Out_writes_( 2 ) PWSTR Units
    )
{
    if ( CodePoint < 0x10000 )
    {
        Units[ 0 ] = static_cast< WCHAR >( CodePoint );
        return 1;
    }

    Units[ 0 ] = static_cast< WCHAR >( 0xD800 + ( ( CodePoint - 0x10000 ) >> 10 ) );
    Units[ 1 ] = static_cast< WCHAR >( 0xDC00 + ( ( CodePoint - 0x10000 ) & 0x3FF ) );
    return 2;
}

template< typename CharType, typename SourceType >
static SIZE_T
MeasureText(
    _In_z_ const SourceType* Text,
    _In_ INT Precision
    )
{
    const SIZE_T Limit = Precision >= 0 ? static_cast< SIZE_T >( Precision ) : static_cast< SIZE_T >( -1 );
    SIZE_T       Count = 0;

    if constexpr ( sizeof( CharType ) == sizeof( SourceType ) )
    {
        while ( Count < Limit && Text[ Count ] != 0 )
        {
            Count++;
        }

        return Count;
    }
    else
    {
        const SourceType* Cursor = Text;

        while ( *Cursor != 0 )
        {
            CharType     Units[ 4 ];
            const SIZE_T Size = EncodeCodePoint( DecodeCodePoint( &Cursor ), Units );

            if ( Count + Size > Limit )
            {
                break;
            }

            Count += Size;
        }

        return Count;
    }
}

template< typename CharType, typename SourceType >
static VOID
PutText(
    _Inout_ Crt::Internal::FormatSink< CharType >& Sink,
    _In_ const Crt::FormatSpecification* Specification,
    _In_z_ const SourceType* Text,
    _In_ SIZE_T Units
    )
{
    const SIZE_T Width    = static_cast< SIZE_T >( Specification->Width );
    const SIZE_T PadCount = Width > Units ? Width - Units : 0;

    if ( Specification->LeftAlign == FALSE )
    {
        PutRepeated( Sink, ' ', PadCount );
    }

    if constexpr ( sizeof( CharType ) == sizeof( SourceType ) )
    {
        for ( SIZE_T Index = 0; Index < Units; Index++ )
        {
            Put( Sink,
                static_cast< ULONG >(
                    static_cast< Crt::Internal::MakeUnsignedCharacter< SourceType > >( Text[ Index ] )
                ) );
        }
    }
    else
    {
        const SourceType* Cursor  = Text;
        SIZE_T            Written = 0;

        while ( Written < Units )
        {
            CharType     Encoded[ 4 ];
            const SIZE_T Size = EncodeCodePoint( DecodeCodePoint( &Cursor ), Encoded );

            for ( SIZE_T Index = 0; Index < Size; Index++ )
            {
                Put( Sink,
                    static_cast< ULONG >(
                        static_cast< Crt::Internal::MakeUnsignedCharacter< CharType > >( Encoded[ Index ] )
                    ) );
            }

            Written += Size;
        }
    }

    if ( Specification->LeftAlign != FALSE )
    {
        PutRepeated( Sink, ' ', PadCount );
    }
}

template< typename CharType >
static bool
IsWideArgument(
    _In_ const Crt::FormatSpecification& Specification,
    _In_ ULONG Options
    )
{
    if ( Specification.Length == Crt::FormatLength::Short )
    {
        return false;
    }

    if ( Specification.Length == Crt::FormatLength::Long )
    {
        return true;
    }

    const bool Upper       = Specification.Conversion == 'S' || Specification.Conversion == 'C';
    const bool WideDefault = sizeof( CharType ) == sizeof( WCHAR ) && ( Options & Crt::Internal::FormatIsoWide ) == 0;

    return Upper != WideDefault;
}

template< typename CharType >
static VOID
FormatInto(
    _Inout_ Crt::Internal::FormatSink< CharType >& Sink,
    _In_z_ const CharType* Format,
    _In_ va_list Arguments,
    _In_ ULONG Options
    )
{
    const CharType* Cursor = Format;

    while ( *Cursor != 0 )
    {
        if ( *Cursor != '%' )
        {
            Put( Sink,
                static_cast< ULONG >( static_cast< Crt::Internal::MakeUnsignedCharacter< CharType > >( *Cursor ) ) );
            Cursor++;
            continue;
        }

        const CharType*          SpecificationStart = Cursor;
        Crt::FormatSpecification Specification;

        Cursor = ParseSpecification( Cursor + 1, &Arguments, &Specification );

        const CHAR Conversion = Specification.Conversion;

        if (
            Conversion != 'd' &&
            Conversion != 'i' &&
            Conversion != 'e' &&
            Conversion != 'E' &&
            Conversion != 'f' &&
            Conversion != 'F' &&
            Conversion != 'g' &&
            Conversion != 'G' &&
            Conversion != 'a' &&
            Conversion != 'A'
           )
        {
            Specification.ForceSign = FALSE;
            Specification.SpaceSign = FALSE;
        }

        switch ( Conversion )
        {
            case 'd':
            case 'i':
            {
                const LONG64  Value = ReadSigned( &Arguments, Specification.Length );
                const ULONG64 Magnitude =
                    Value < 0 ? 0 - static_cast< ULONG64 >( Value ) : static_cast< ULONG64 >( Value );

                WriteInteger( Sink, &Specification, Magnitude, Value < 0, 10, FALSE );
                break;
            }

            case 'u':
                WriteInteger(
                    Sink,
                    &Specification,
                    ReadUnsigned( &Arguments, Specification.Length ),
                    FALSE,
                    10,
                    FALSE
                );
                break;

            case 'x':
            case 'X':
                WriteInteger(
                    Sink,
                    &Specification,
                    ReadUnsigned( &Arguments, Specification.Length ),
                    FALSE,
                    16,
                    Conversion == 'X'
                );
                break;

            case 'o':
                WriteInteger( Sink, &Specification, ReadUnsigned( &Arguments, Specification.Length ), FALSE, 8, FALSE );
                break;

            case 'p':
                Specification.Precision = sizeof( PVOID ) * 2;
                Specification.Alternate = FALSE;

                WriteInteger(
                    Sink,
                    &Specification,
                    reinterpret_cast< ULONG_PTR >( va_arg( Arguments, PVOID ) ),
                    FALSE,
                    16,
                    TRUE
                );
                break;

            case 'c':
            case 'C':
            {
                const INT Value     = va_arg( Arguments, INT );
                ULONG     CodePoint = static_cast< UCHAR >( Value );
                CharType  Units[ 4 ];
                SIZE_T    Count = 1;

                if ( IsWideArgument< CharType >( Specification, Options ) )
                {
                    CodePoint = static_cast< WCHAR >( Value );

                    if ( CodePoint >= 0xD800 && CodePoint <= 0xDFFF )
                    {
                        CodePoint = ReplacementCharacter;
                    }

                    Count = EncodeCodePoint( CodePoint, Units );
                }
                else if constexpr ( sizeof( CharType ) == sizeof( CHAR ) )
                {
                    Units[ 0 ] = static_cast< CharType >( Value );
                }
                else
                {
                    Count = EncodeCodePoint( CodePoint, Units );
                }

                const SIZE_T Width    = static_cast< SIZE_T >( Specification.Width );
                const SIZE_T PadCount = Width > Count ? Width - Count : 0;

                if ( Specification.LeftAlign == FALSE )
                {
                    PutRepeated( Sink, ' ', PadCount );
                }

                for ( SIZE_T Index = 0; Index < Count; Index++ )
                {
                    Put( Sink,
                        static_cast< ULONG >(
                            static_cast< Crt::Internal::MakeUnsignedCharacter< CharType > >( Units[ Index ] )
                        ) );
                }

                if ( Specification.LeftAlign != FALSE )
                {
                    PutRepeated( Sink, ' ', PadCount );
                }

                break;
            }

            case 's':
            case 'S':
            {
                if ( IsWideArgument< CharType >( Specification, Options ) )
                {
                    PCWSTR Wide = va_arg( Arguments, PCWSTR );

                    if ( Wide == nullptr )
                    {
                        Wide = L"(null)";
                    }

                    PutText( Sink, &Specification, Wide, MeasureText< CharType >( Wide, Specification.Precision ) );
                }
                else
                {
                    PCSTR Narrow = va_arg( Arguments, PCSTR );

                    if ( Narrow == nullptr )
                    {
                        Narrow = "(null)";
                    }

                    PutText( Sink, &Specification, Narrow, MeasureText< CharType >( Narrow, Specification.Precision ) );
                }

                break;
            }

            case 'e':
            case 'E':
            case 'f':
            case 'F':
            case 'g':
            case 'G':
            case 'a':
            case 'A':
            {
                const ULONG64                           Bits      = va_arg( Arguments, ULONG64 );
                const Crt::Internal::FloatFormatRoutine Formatter = FindFloatFormatter();

                if ( Formatter != nullptr )
                {
                    WriteFloat( Sink, &Specification, Bits, Formatter );
                    break;
                }

                for ( const CharType* Character = SpecificationStart; Character < Cursor; Character++ )
                {
                    Put( Sink,
                        static_cast< ULONG >(
                            static_cast< Crt::Internal::MakeUnsignedCharacter< CharType > >( *Character )
                        ) );
                }

                break;
            }

            case '%':
                Put( Sink, '%' );
                break;

            default:
                while ( *SpecificationStart != 0 )
                {
                    Put( Sink,
                        static_cast< ULONG >(
                            static_cast< Crt::Internal::MakeUnsignedCharacter< CharType > >( *SpecificationStart )
                        ) );
                    SpecificationStart++;
                }

                Cursor = SpecificationStart;
                break;
        }
    }
}

SIZE_T
Crt::Internal::FormatCharacters(
    _Out_writes_opt_( Capacity ) PSTR Buffer,
    _In_ SIZE_T Capacity,
    _In_z_ _Printf_format_string_ PCSTR Format,
    _In_ va_list Arguments,
    _In_ ULONG Options
    ) noexcept
{
    Crt::Internal::FormatSink< CHAR > Sink = { Buffer, Buffer != nullptr ? Capacity : 0, 0 };

    FormatInto( Sink, Format, Arguments, Options );

    return Sink.Length;
}

SIZE_T
Crt::Internal::FormatCharacters(
    _Out_writes_opt_( Capacity ) PWSTR Buffer,
    _In_ SIZE_T Capacity,
    _In_z_ _Printf_format_string_ PCWSTR Format,
    _In_ va_list Arguments,
    _In_ ULONG Options
    ) noexcept
{
    Crt::Internal::FormatSink< WCHAR > Sink = { Buffer, Buffer != nullptr ? Capacity : 0, 0 };

    FormatInto( Sink, Format, Arguments, Options );

    return Sink.Length;
}

ULONG
Crt::Internal::DecodeUtf8(
    _Inout_ PCSTR* Cursor
    ) noexcept
{
    return DecodeCodePoint( Cursor );
}

SIZE_T
Crt::Internal::EncodeUtf8(
    _In_ ULONG CodePoint,
    _Out_writes_( 4 ) PSTR Units
    ) noexcept
{
    return EncodeCodePoint( CodePoint, Units );
}

ULONG
Crt::Internal::DecodeUtf16(
    _Inout_ PCWSTR* Cursor
    ) noexcept
{
    return DecodeCodePoint( Cursor );
}

SIZE_T
Crt::Internal::EncodeUtf16(
    _In_ ULONG CodePoint,
    _Out_writes_( 2 ) PWSTR Units
    ) noexcept
{
    return EncodeCodePoint( CodePoint, Units );
}

SIZE_T
Crt::FormatStringV(
    _Out_writes_opt_( BufferSize ) PSTR Buffer,
    _In_ SIZE_T BufferSize,
    _In_z_ _Printf_format_string_ PCSTR Format,
    _In_ va_list Arguments
    )
{
    const SIZE_T Capacity = BufferSize != 0 ? BufferSize - 1 : 0;
    const SIZE_T Length =
        Crt::Internal::FormatCharacters( BufferSize != 0 ? Buffer : nullptr, Capacity, Format, Arguments, 0 );

    if ( BufferSize != 0 )
    {
        Buffer[ Length < Capacity ? Length : Capacity ] = '\0';
    }

    return Length;
}

SIZE_T
__cdecl Crt::FormatString(
    _Out_writes_opt_( BufferSize ) PSTR Buffer,
    _In_ SIZE_T                         BufferSize,
    _In_z_ _Printf_format_string_ PCSTR Format,
    ...
)
{
    va_list Arguments;
    va_start( Arguments, Format );

    const SIZE_T Length = Crt::FormatStringV( Buffer, BufferSize, Format, Arguments );

    va_end( Arguments );

    return Length;
}

SIZE_T
Crt::FormatWideStringV(
    _Out_writes_opt_( BufferSize ) PWSTR Buffer,
    _In_ SIZE_T BufferSize,
    _In_z_ _Printf_format_string_ PCWSTR Format,
    _In_ va_list Arguments
    )
{
    const SIZE_T Capacity = BufferSize != 0 ? BufferSize - 1 : 0;
    const SIZE_T Length =
        Crt::Internal::FormatCharacters( BufferSize != 0 ? Buffer : nullptr, Capacity, Format, Arguments, 0 );

    if ( BufferSize != 0 )
    {
        Buffer[ Length < Capacity ? Length : Capacity ] = L'\0';
    }

    return Length;
}

SIZE_T
__cdecl Crt::FormatWideString(
    _Out_writes_opt_( BufferSize ) PWSTR Buffer,
    _In_ SIZE_T                          BufferSize,
    _In_z_ _Printf_format_string_ PCWSTR Format,
    ...
)
{
    va_list Arguments;
    va_start( Arguments, Format );

    const SIZE_T Length = Crt::FormatWideStringV( Buffer, BufferSize, Format, Arguments );

    va_end( Arguments );

    return Length;
}
