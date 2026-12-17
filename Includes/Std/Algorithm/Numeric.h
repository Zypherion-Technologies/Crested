#pragma once

#include "Std/Core/Concepts.h"
#include "Std/Core/Functional.h"

namespace Std
{
    template< typename Iterator, typename Type, typename BinaryOperation = Plus >
    [[nodiscard]]
    constexpr Type
    Accumulate(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Type Initial,
        _In_ BinaryOperation Operation = {}
        )
    {
        for ( ; First != Last; ++First )
        {
            Initial = Operation( Std::Move( Initial ), *First );
        }

        return Initial;
    }

    template< typename LeftIterator, typename RightIterator, typename Type >
    [[nodiscard]]
    constexpr Type
    InnerProduct(
        _In_ LeftIterator First,
        _In_ LeftIterator Last,
        _In_ RightIterator Second,
        _In_ Type Initial
        )
    {
        for ( ; First != Last; ++First, ++Second )
        {
            Initial = Std::Move( Initial ) + *First * *Second;
        }

        return Initial;
    }

    template< typename InputIterator, typename OutputIterator, typename BinaryOperation = Plus >
    constexpr OutputIterator
    PartialSum(
        _In_ InputIterator First,
        _In_ InputIterator Last,
        _In_ OutputIterator Destination,
        _In_ BinaryOperation Operation = {}
        )
    {
        if ( First == Last )
        {
            return Destination;
        }

        auto Sum = *First;

        *Destination = Sum;

        while ( ++First != Last )
        {
            Sum            = Operation( Std::Move( Sum ), *First );
            *++Destination = Sum;
        }

        return ++Destination;
    }

    template< typename InputIterator, typename OutputIterator >
    constexpr OutputIterator
    AdjacentDifference(
        _In_ InputIterator First,
        _In_ InputIterator Last,
        _In_ OutputIterator Destination
        )
    {
        if ( First == Last )
        {
            return Destination;
        }

        auto Previous = *First;

        *Destination = Previous;

        while ( ++First != Last )
        {
            auto Current   = *First;
            *++Destination = Current - Previous;
            Previous       = Std::Move( Current );
        }

        return ++Destination;
    }

    template< typename Iterator, typename Type >
    constexpr VOID
    Iota(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Type Value
        )
    {
        for ( ; First != Last; ++First, ++Value )
        {
            *First = Value;
        }
    }

    template< Integral Type >
    [[nodiscard]]
    constexpr Type
    Gcd(
        _In_ Type Left,
        _In_ Type Right
        )
    {
        using UnsignedType = MakeUnsigned< Type >;

        UnsignedType LeftMagnitude  = Left < 0 ? static_cast< UnsignedType >( 0 - static_cast< UnsignedType >( Left ) )
                                               : static_cast< UnsignedType >( Left );
        UnsignedType RightMagnitude = Right < 0
                                          ? static_cast< UnsignedType >( 0 - static_cast< UnsignedType >( Right ) )
                                          : static_cast< UnsignedType >( Right );

        while ( RightMagnitude != 0 )
        {
            const UnsignedType Remainder = LeftMagnitude % RightMagnitude;

            LeftMagnitude  = RightMagnitude;
            RightMagnitude = Remainder;
        }

        return static_cast< Type >( LeftMagnitude );
    }

    template< Integral Type >
    [[nodiscard]]
    constexpr Type
    Lcm(
        _In_ Type Left,
        _In_ Type Right
        )
    {
        if ( Left == 0 || Right == 0 )
        {
            return 0;
        }

        const Type Divisor = Gcd( Left, Right );
        const Type Product = Left / Divisor * Right;

        return Product < 0 ? static_cast< Type >( -Product ) : Product;
    }
}
