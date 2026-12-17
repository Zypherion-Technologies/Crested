#pragma once

#include "Std/Algorithm/NonModifying.h"
#include "Std/Core/Functional.h"
#include "Std/Core/Iterator.h"

namespace Std
{
    template< typename InputIterator, typename OutputIterator >
    constexpr OutputIterator
    Copy(
        _In_ InputIterator First,
        _In_ InputIterator Last,
        _In_ OutputIterator Destination
        )
    {
        for ( ; First != Last; ++First, ++Destination )
        {
            *Destination = *First;
        }

        return Destination;
    }

    template< typename InputIterator, typename OutputIterator, typename Predicate >
    constexpr OutputIterator
    CopyIf(
        _In_ InputIterator First,
        _In_ InputIterator Last,
        _In_ OutputIterator Destination,
        _In_ Predicate Condition
        )
    {
        for ( ; First != Last; ++First )
        {
            if ( Condition( *First ) )
            {
                *Destination = *First;
                ++Destination;
            }
        }

        return Destination;
    }

    template< typename InputIterator, typename OutputIterator >
    constexpr OutputIterator
    CopyN(
        _In_ InputIterator First,
        _In_ SIZE_T Count,
        _In_ OutputIterator Destination
        )
    {
        for ( ; Count != 0; Count--, ++First, ++Destination )
        {
            *Destination = *First;
        }

        return Destination;
    }

    template< typename InputIterator, typename OutputIterator >
    constexpr OutputIterator
    CopyBackward(
        _In_ InputIterator First,
        _In_ InputIterator Last,
        _In_ OutputIterator DestinationLast
        )
    {
        while ( First != Last )
        {
            *--DestinationLast = *--Last;
        }

        return DestinationLast;
    }

    template< typename InputIterator, typename OutputIterator >
    constexpr OutputIterator
    Move(
        _In_ InputIterator First,
        _In_ InputIterator Last,
        _In_ OutputIterator Destination
        )
    {
        for ( ; First != Last; ++First, ++Destination )
        {
            *Destination = Std::Move( *First );
        }

        return Destination;
    }

    template< typename InputIterator, typename OutputIterator >
    constexpr OutputIterator
    MoveBackward(
        _In_ InputIterator First,
        _In_ InputIterator Last,
        _In_ OutputIterator DestinationLast
        )
    {
        while ( First != Last )
        {
            *--DestinationLast = Std::Move( *--Last );
        }

        return DestinationLast;
    }

    template< typename Iterator, typename Type >
    constexpr VOID
    Fill(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ const Type& Value
        )
    {
        for ( ; First != Last; ++First )
        {
            *First = Value;
        }
    }

    template< typename Iterator, typename Type >
    constexpr Iterator
    FillN(
        _In_ Iterator First,
        _In_ SIZE_T Count,
        _In_ const Type& Value
        )
    {
        for ( ; Count != 0; Count--, ++First )
        {
            *First = Value;
        }

        return First;
    }

    template< typename InputIterator, typename OutputIterator, typename UnaryOperation >
    constexpr OutputIterator
    Transform(
        _In_ InputIterator First,
        _In_ InputIterator Last,
        _In_ OutputIterator Destination,
        _In_ UnaryOperation Operation
        )
    {
        for ( ; First != Last; ++First, ++Destination )
        {
            *Destination = Operation( *First );
        }

        return Destination;
    }

    template< typename LeftIterator, typename RightIterator, typename OutputIterator, typename BinaryOperation >
    constexpr OutputIterator
    Transform(
        _In_ LeftIterator First,
        _In_ LeftIterator Last,
        _In_ RightIterator Second,
        _In_ OutputIterator Destination,
        _In_ BinaryOperation Operation
        )
    {
        for ( ; First != Last; ++First, ++Second, ++Destination )
        {
            *Destination = Operation( *First, *Second );
        }

        return Destination;
    }

    template< typename Iterator, typename Generator >
    constexpr VOID
    Generate(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Generator Producer
        )
    {
        for ( ; First != Last; ++First )
        {
            *First = Producer();
        }
    }

    template< typename Iterator, typename Generator >
    constexpr Iterator
    GenerateN(
        _In_ Iterator First,
        _In_ SIZE_T Count,
        _In_ Generator Producer
        )
    {
        for ( ; Count != 0; Count--, ++First )
        {
            *First = Producer();
        }

        return First;
    }

    template< typename Iterator, typename Type >
    constexpr VOID
    Replace(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ const Type& OldValue,
        _In_ const Type& NewValue
        )
    {
        for ( ; First != Last; ++First )
        {
            if ( *First == OldValue )
            {
                *First = NewValue;
            }
        }
    }

    template< typename Iterator, typename Predicate, typename Type >
    constexpr VOID
    ReplaceIf(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition,
        _In_ const Type& NewValue
        )
    {
        for ( ; First != Last; ++First )
        {
            if ( Condition( *First ) )
            {
                *First = NewValue;
            }
        }
    }

    template< typename Iterator, typename Predicate >
    [[nodiscard]]
    constexpr Iterator
    RemoveIf(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        First = FindIf( First, Last, Condition );

        if ( First == Last )
        {
            return First;
        }

        for ( Iterator Current = Std::Next( First ); Current != Last; ++Current )
        {
            if ( !Condition( *Current ) )
            {
                *First = Std::Move( *Current );
                ++First;
            }
        }

        return First;
    }

    template< typename Iterator, typename Type >
    [[nodiscard]]
    constexpr Iterator
    Remove(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ const Type& Value
        )
    {
        First = Find( First, Last, Value );

        if ( First == Last )
        {
            return First;
        }

        for ( Iterator Current = Std::Next( First ); Current != Last; ++Current )
        {
            if ( !( *Current == Value ) )
            {
                *First = Std::Move( *Current );
                ++First;
            }
        }

        return First;
    }

    template< typename Iterator, typename BinaryPredicate = EqualTo >
    [[nodiscard]]
    constexpr Iterator
    Unique(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ BinaryPredicate Predicate = {}
        )
    {
        if ( First == Last )
        {
            return Last;
        }

        Iterator Result = First;

        while ( ++First != Last )
        {
            if ( !Predicate( *Result, *First ) && ++Result != First )
            {
                *Result = Std::Move( *First );
            }
        }

        return ++Result;
    }

    template< typename Iterator >
    constexpr VOID
    Reverse(
        _In_ Iterator First,
        _In_ Iterator Last
        )
    {
        while ( First != Last && First != --Last )
        {
            IteratorSwap( First, Last );
            ++First;
        }
    }

    template< typename Iterator >
    constexpr Iterator
    Rotate(
        _In_ Iterator First,
        _In_ Iterator Middle,
        _In_ Iterator Last
        )
    {
        if ( First == Middle )
        {
            return Last;
        }

        if ( Middle == Last )
        {
            return First;
        }

        const SSIZE_T TailLength = Distance( Middle, Last );

        Reverse( First, Middle );
        Reverse( Middle, Last );
        Reverse( First, Last );

        return Std::Next( First, TailLength );
    }

    template< typename LeftIterator, typename RightIterator >
    constexpr RightIterator
    SwapRanges(
        _In_ LeftIterator First,
        _In_ LeftIterator Last,
        _In_ RightIterator Second
        )
    {
        for ( ; First != Last; ++First, ++Second )
        {
            Std::Swap( *First, *Second );
        }

        return Second;
    }
}
