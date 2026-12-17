#pragma once

#include "Crt/Core/Word.h"
#include "Std/Core/Concepts.h"

namespace Std
{
    template< UnsignedIntegral Type >
    inline constexpr ULONG BitCount = sizeof( Type ) * 8;

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr ULONG
    PopCount(
        _In_ Type Value
        ) noexcept
    {
        ULONG64 Bits = Value;

        Bits = Bits - ( ( Bits >> 1 ) & 0x5555555555555555ULL );
        Bits = ( Bits & 0x3333333333333333ULL ) + ( ( Bits >> 2 ) & 0x3333333333333333ULL );
        Bits = ( Bits + ( Bits >> 4 ) ) & 0x0F0F0F0F0F0F0F0FULL;

        return static_cast< ULONG >( ( Bits * 0x0101010101010101ULL ) >> 56 );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr ULONG
    CountLeadingZeros(
        _In_ Type Value
        ) noexcept
    {
        constexpr ULONG Unused = 64 - BitCount< Type >;

        if ( Value == 0 )
        {
            return BitCount< Type >;
        }

        const ULONG64 Bits = Value;

        if ( !IsConstantEvaluated() )
        {
            return Crt::CountLeadingZeros64( Bits ) - Unused;
        }

        ULONG Count = 0;

        for ( ULONG64 Mask = 1ULL << 63; ( Bits & Mask ) == 0; Mask >>= 1 )
        {
            Count++;
        }

        return Count - Unused;
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr ULONG
    CountTrailingZeros(
        _In_ Type Value
        ) noexcept
    {
        if ( Value == 0 )
        {
            return BitCount< Type >;
        }

        const ULONG64 Bits = Value;

        if ( !IsConstantEvaluated() )
        {
            return Crt::CountTrailingZeros64( Bits );
        }

        ULONG Count = 0;

        for ( ULONG64 Mask = 1; ( Bits & Mask ) == 0; Mask <<= 1 )
        {
            Count++;
        }

        return Count;
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr ULONG
    CountLeadingOnes(
        _In_ Type Value
        ) noexcept
    {
        return CountLeadingZeros( static_cast< Type >( ~Value ) );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr ULONG
    CountTrailingOnes(
        _In_ Type Value
        ) noexcept
    {
        return CountTrailingZeros( static_cast< Type >( ~Value ) );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr Type
    RotateLeft(
        _In_ Type Value,
        _In_ INT Count
        ) noexcept
    {
        constexpr ULONG Mask  = BitCount< Type > - 1;
        const ULONG     Shift = static_cast< ULONG >( Count ) & Mask;

        if ( Shift == 0 )
        {
            return Value;
        }

        return static_cast< Type >( ( Value << Shift ) | ( Value >> ( BitCount< Type > - Shift ) ) );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr Type
    RotateRight(
        _In_ Type Value,
        _In_ INT Count
        ) noexcept
    {
        return RotateLeft( Value, -Count );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr Type
    ByteSwap(
        _In_ Type Value
        ) noexcept
    {
        Type Result = 0;

        for ( ULONG Index = 0; Index < sizeof( Type ); Index++ )
        {
            Result = static_cast< Type >( ( Result << 8 ) | ( ( Value >> ( Index * 8 ) ) & 0xFF ) );
        }

        return Result;
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr bool
    IsPowerOfTwo(
        _In_ Type Value
        ) noexcept
    {
        return Value != 0 && ( Value & ( Value - 1 ) ) == 0;
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr ULONG
    BitWidth(
        _In_ Type Value
        ) noexcept
    {
        return BitCount< Type > - CountLeadingZeros( Value );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr Type
    BitFloor(
        _In_ Type Value
        ) noexcept
    {
        return Value == 0 ? 0 : static_cast< Type >( Type( 1 ) << ( BitWidth( Value ) - 1 ) );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr Type
    BitCeil(
        _In_ Type Value
        ) noexcept
    {
        if ( Value <= 1 )
        {
            return 1;
        }

        const ULONG Width = BitWidth( static_cast< Type >( Value - 1 ) );

        return Width >= BitCount< Type > ? 0 : static_cast< Type >( Type( 1 ) << Width );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr Type
    AlignDown(
        _In_ Type Value,
        _In_ Type Alignment
        ) noexcept
    {
        return static_cast< Type >( Value & ~( Alignment - 1 ) );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr Type
    AlignUp(
        _In_ Type Value,
        _In_ Type Alignment
        ) noexcept
    {
        return static_cast< Type >( ( Value + ( Alignment - 1 ) ) & ~( Alignment - 1 ) );
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr bool
    IsAligned(
        _In_ Type Value,
        _In_ Type Alignment
        ) noexcept
    {
        return ( Value & ( Alignment - 1 ) ) == 0;
    }

    template< typename To, typename From >
    [[nodiscard]]
    constexpr To
    BitCast(
        _In_ const From& Value
        ) noexcept
    {
        static_assert( sizeof( To ) == sizeof( From ), "BitCast needs types of the same size." );

        return __builtin_bit_cast( To, Value );
    }
}
