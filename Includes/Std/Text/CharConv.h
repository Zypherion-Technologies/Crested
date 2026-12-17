#pragma once

#include "Crt/Memory/Memory.h"
#include "Crt/Text/Number.h"
#include "Std/Core/Concepts.h"
#include "Std/Core/Limits.h"

namespace Std
{
    enum class CharsFormat : UCHAR
    {
        Scientific = 1,
        Fixed      = 2,
        Hex        = 4,
        General    = Scientific | Fixed
    };

    enum class NumberError : UCHAR
    {
        None,
        Invalid,
        OutOfRange,
        BufferTooSmall
    };

    struct ToCharsResult
    {
        PSTR        Pointer;
        NumberError Error;
    };

    template< typename CharType >
    struct FromCharsResult
    {
        const CharType* Pointer;
        NumberError     Error;
    };
}

namespace Std::Internal
{
    inline ToCharsResult
    CopyFloatText(
        _Out_writes_to_ptr_( Last ) PSTR First,
        _In_ PSTR Last,
        _In_ const Crt::Internal::FloatText& Text
        ) noexcept
    {
        if ( static_cast< SIZE_T >( Last - First ) < Text.Length )
        {
            return { Last, NumberError::BufferTooSmall };
        }

        for ( ULONG Index = 0; Index < Text.PieceCount; Index++ )
        {
            const Crt::Internal::FloatPiece& Piece = Text.Pieces[ Index ];

            if ( Piece.Length > 32 )
            {
                if ( Piece.Text != nullptr )
                {
                    memcpy( First, Piece.Text, Piece.Length );
                }
                else
                {
                    memset( First, Piece.Fill, Piece.Length );
                }
            }
            else if ( Piece.Text != nullptr )
            {
                for ( SIZE_T Offset = 0; Offset < Piece.Length; Offset++ )
                {
                    First[ Offset ] = Piece.Text[ Offset ];
                }
            }
            else
            {
                for ( SIZE_T Offset = 0; Offset < Piece.Length; Offset++ )
                {
                    First[ Offset ] = Piece.Fill;
                }
            }

            First += Piece.Length;
        }

        return { First, NumberError::None };
    }

    inline CHAR
    FormatConversion(
        _In_ CharsFormat Format
        ) noexcept
    {
        switch ( Format )
        {
            case CharsFormat::Scientific:
                return 'e';

            case CharsFormat::Fixed:
                return 'f';

            case CharsFormat::Hex:
                return 'a';

            default:
                return 'g';
        }
    }

    inline ToCharsResult
    FloatToChars(
        _Out_writes_to_ptr_( Last ) PSTR First,
        _In_ PSTR Last,
        _In_ double Value,
        _In_ CHAR Conversion,
        _In_ INT Precision,
        _In_ ULONG Flags
        ) noexcept
    {
        Crt::Internal::FloatText Text;

        Crt::Internal::FormatFloat( Value, Conversion, Precision, Flags | Crt::Internal::FloatNoHexPrefix, Text );

        return CopyFloatText( First, Last, Text );
    }

    inline ULONG
    FloatParseFlags(
        _In_ CharsFormat Format
        ) noexcept
    {
        ULONG Flags = Crt::ParseNoPlusSign | Crt::ParseNoHexadecimal;

        if ( Format == CharsFormat::Hex )
        {
            Flags = Crt::ParseNoPlusSign | Crt::ParseHexadecimal;
        }
        else if ( Format == CharsFormat::Fixed )
        {
            Flags |= Crt::ParseNoExponent;
        }
        else if ( Format == CharsFormat::Scientific )
        {
            Flags |= Crt::ParseNeedExponent;
        }

        return Flags;
    }
}

namespace Std
{
    template< Integral Type >
    ToCharsResult
    ToChars(
        _Out_writes_to_ptr_( Last ) PSTR First,
        _In_ PSTR Last,
        _In_ Type Value,
        _In_ INT Base = 10
        ) noexcept
    {
        using UnsignedType = MakeUnsigned< Type >;

        CHAR         Buffer[ 72 ];
        PSTR         Cursor    = Buffer + sizeof( Buffer );
        bool         Negative  = false;
        UnsignedType Magnitude = static_cast< UnsignedType >( Value );

        if ( Base < 2 || Base > 36 )
        {
            return { First, NumberError::Invalid };
        }

        if constexpr ( IsSigned< Type > )
        {
            if ( Value < 0 )
            {
                Negative  = true;
                Magnitude = static_cast< UnsignedType >( 0 - Magnitude );
            }
        }

        do
        {
            *--Cursor  = "0123456789abcdefghijklmnopqrstuvwxyz"[ Magnitude % static_cast< UnsignedType >( Base ) ];
            Magnitude /= static_cast< UnsignedType >( Base );
        } while ( Magnitude != 0 );

        if ( Negative )
        {
            *--Cursor = '-';
        }

        const SIZE_T Length = static_cast< SIZE_T >( Buffer + sizeof( Buffer ) - Cursor );

        if ( static_cast< SIZE_T >( Last - First ) < Length )
        {
            return { Last, NumberError::BufferTooSmall };
        }

        for ( SIZE_T Index = 0; Index < Length; Index++ )
        {
            First[ Index ] = Cursor[ Index ];
        }

        return { First + Length, NumberError::None };
    }

    inline ToCharsResult
    ToChars(
        _Out_writes_to_ptr_( Last ) PSTR First,
        _In_ PSTR Last,
        _In_ double Value
        ) noexcept
    {
        return Internal::FloatToChars( First, Last, Value, '\0', -1, Crt::Internal::FloatShortest );
    }

    inline ToCharsResult
    ToChars(
        _Out_writes_to_ptr_( Last ) PSTR First,
        _In_ PSTR Last,
        _In_ float Value
        ) noexcept
    {
        return Internal::FloatToChars(
            First,
            Last,
            Value,
            '\0',
            -1,
            Crt::Internal::FloatShortest | Crt::Internal::FloatSingle
        );
    }

    inline ToCharsResult
    ToChars(
        _Out_writes_to_ptr_( Last ) PSTR First,
        _In_ PSTR Last,
        _In_ double Value,
        _In_ CharsFormat Format
        ) noexcept
    {
        return Internal::FloatToChars(
            First,
            Last,
            Value,
            Internal::FormatConversion( Format ),
            -1,
            Crt::Internal::FloatShortest
        );
    }

    inline ToCharsResult
    ToChars(
        _Out_writes_to_ptr_( Last ) PSTR First,
        _In_ PSTR Last,
        _In_ float Value,
        _In_ CharsFormat Format
        ) noexcept
    {
        return Internal::FloatToChars(
            First,
            Last,
            Value,
            Internal::FormatConversion( Format ),
            -1,
            Crt::Internal::FloatShortest | Crt::Internal::FloatSingle
        );
    }

    inline ToCharsResult
    ToChars(
        _Out_writes_to_ptr_( Last ) PSTR First,
        _In_ PSTR Last,
        _In_ double Value,
        _In_ CharsFormat Format,
        _In_ INT Precision
        ) noexcept
    {
        return Internal::FloatToChars( First, Last, Value, Internal::FormatConversion( Format ), Precision, 0 );
    }

    inline ToCharsResult
    ToChars(
        _Out_writes_to_ptr_( Last ) PSTR First,
        _In_ PSTR Last,
        _In_ float Value,
        _In_ CharsFormat Format,
        _In_ INT Precision
        ) noexcept
    {
        const ULONG Flags = Format == CharsFormat::Hex ? Crt::Internal::FloatSingle : 0;

        return Internal::FloatToChars( First, Last, Value, Internal::FormatConversion( Format ), Precision, Flags );
    }

    template< Integral Type, typename CharType >
    FromCharsResult< CharType >
    FromChars(
        _In_reads_( Last - First ) const CharType* First,
        _In_ const CharType* Last,
        _Out_ Type& Value,
        _In_ INT Base = 10
        ) noexcept
    {
        ULONG64 Magnitude = 0;
        bool    Negative  = false;
        bool    Overflow  = false;

        if ( Base < 2 || Base > 36 || ( !IsSigned< Type > && First != Last && *First == '-' ) )
        {
            return { First, NumberError::Invalid };
        }

        const SIZE_T Used = Crt::ParseInteger(
            First,
            static_cast< SIZE_T >( Last - First ),
            static_cast< ULONG >( Base ),
            Magnitude,
            Negative,
            Overflow,
            Crt::ParseNoPlusSign | Crt::ParseNoPrefix
        );

        if ( Used == 0 )
        {
            return { First, NumberError::Invalid };
        }

        using UnsignedType = MakeUnsigned< Type >;

        const ULONG64 Limit = Negative ? static_cast< ULONG64 >( static_cast< UnsignedType >(
                                             0 - static_cast< UnsignedType >( NumericLimits< Type >::Minimum() )
                                         ) )
                                       : static_cast< ULONG64 >( NumericLimits< Type >::Maximum() );

        if ( Overflow || Magnitude > Limit )
        {
            return { First + Used, NumberError::OutOfRange };
        }

        Value = static_cast< Type >( Negative ? 0 - Magnitude : Magnitude );

        return { First + Used, NumberError::None };
    }

    template< typename CharType >
    FromCharsResult< CharType >
    FromChars(
        _In_reads_( Last - First ) const CharType* First,
        _In_ const CharType* Last,
        _Out_ double& Value,
        _In_ CharsFormat Format = CharsFormat::General
        ) noexcept
    {
        double       Result     = 0.0;
        bool         OutOfRange = false;
        const SIZE_T Used       = Crt::ParseDouble(
            First,
            static_cast< SIZE_T >( Last - First ),
            Result,
            OutOfRange,
            Internal::FloatParseFlags( Format )
        );

        if ( Used == 0 )
        {
            return { First, NumberError::Invalid };
        }

        if ( OutOfRange )
        {
            return { First + Used, NumberError::OutOfRange };
        }

        Value = Result;

        return { First + Used, NumberError::None };
    }

    template< typename CharType >
    FromCharsResult< CharType >
    FromChars(
        _In_reads_( Last - First ) const CharType* First,
        _In_ const CharType* Last,
        _Out_ float& Value,
        _In_ CharsFormat Format = CharsFormat::General
        ) noexcept
    {
        float        Result     = 0.0f;
        bool         OutOfRange = false;
        const SIZE_T Used       = Crt::ParseFloat(
            First,
            static_cast< SIZE_T >( Last - First ),
            Result,
            OutOfRange,
            Internal::FloatParseFlags( Format )
        );

        if ( Used == 0 )
        {
            return { First, NumberError::Invalid };
        }

        if ( OutOfRange )
        {
            return { First + Used, NumberError::OutOfRange };
        }

        Value = Result;

        return { First + Used, NumberError::None };
    }
}
