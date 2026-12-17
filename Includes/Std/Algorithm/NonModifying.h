#pragma once

#include "Std/Core/Functional.h"
#include "Std/Core/Iterator.h"
#include "Std/Core/Pair.h"

namespace Std
{
    template< typename Iterator, typename Predicate >
    [[nodiscard]]
    constexpr bool
    AllOf(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        for ( ; First != Last; ++First )
        {
            if ( !Condition( *First ) )
            {
                return false;
            }
        }

        return true;
    }

    template< typename Iterator, typename Predicate >
    [[nodiscard]]
    constexpr bool
    AnyOf(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        for ( ; First != Last; ++First )
        {
            if ( Condition( *First ) )
            {
                return true;
            }
        }

        return false;
    }

    template< typename Iterator, typename Predicate >
    [[nodiscard]]
    constexpr bool
    NoneOf(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        return !AnyOf( First, Last, Condition );
    }

    template< typename Iterator, typename Function >
    constexpr Function
    ForEach(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Function Action
        )
    {
        for ( ; First != Last; ++First )
        {
            Action( *First );
        }

        return Action;
    }

    template< typename Iterator, typename Type >
    [[nodiscard]]
    constexpr Iterator
    Find(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ const Type& Value
        )
    {
        for ( ; First != Last; ++First )
        {
            if ( *First == Value )
            {
                break;
            }
        }

        return First;
    }

    template< typename Iterator, typename Predicate >
    [[nodiscard]]
    constexpr Iterator
    FindIf(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        for ( ; First != Last; ++First )
        {
            if ( Condition( *First ) )
            {
                break;
            }
        }

        return First;
    }

    template< typename Iterator, typename Predicate >
    [[nodiscard]]
    constexpr Iterator
    FindIfNot(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        for ( ; First != Last; ++First )
        {
            if ( !Condition( *First ) )
            {
                break;
            }
        }

        return First;
    }

    template< typename Iterator, typename Type >
    [[nodiscard]]
    constexpr SIZE_T
    Count(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ const Type& Value
        )
    {
        SIZE_T Matches = 0;

        for ( ; First != Last; ++First )
        {
            if ( *First == Value )
            {
                Matches++;
            }
        }

        return Matches;
    }

    template< typename Iterator, typename Predicate >
    [[nodiscard]]
    constexpr SIZE_T
    CountIf(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        SIZE_T Matches = 0;

        for ( ; First != Last; ++First )
        {
            if ( Condition( *First ) )
            {
                Matches++;
            }
        }

        return Matches;
    }

    template< typename LeftIterator, typename RightIterator, typename BinaryPredicate = EqualTo >
    [[nodiscard]]
    constexpr Pair< LeftIterator, RightIterator >
    Mismatch(
        _In_ LeftIterator LeftFirst,
        _In_ LeftIterator LeftLast,
        _In_ RightIterator RightFirst,
        _In_ RightIterator RightLast,
        _In_ BinaryPredicate Predicate = {}
        )
    {
        while ( LeftFirst != LeftLast && RightFirst != RightLast && Predicate( *LeftFirst, *RightFirst ) )
        {
            ++LeftFirst;
            ++RightFirst;
        }

        return Pair< LeftIterator, RightIterator >( LeftFirst, RightFirst );
    }

    template< typename LeftIterator, typename RightIterator, typename BinaryPredicate = EqualTo >
    [[nodiscard]]
    constexpr bool
    Equal(
        _In_ LeftIterator LeftFirst,
        _In_ LeftIterator LeftLast,
        _In_ RightIterator RightFirst,
        _In_ RightIterator RightLast,
        _In_ BinaryPredicate Predicate = {}
        )
    {
        if constexpr ( RandomAccessIterator< LeftIterator > && RandomAccessIterator< RightIterator > )
        {
            if ( LeftLast - LeftFirst != RightLast - RightFirst )
            {
                return false;
            }
        }

        for ( ; LeftFirst != LeftLast && RightFirst != RightLast; ++LeftFirst, ++RightFirst )
        {
            if ( !Predicate( *LeftFirst, *RightFirst ) )
            {
                return false;
            }
        }

        return LeftFirst == LeftLast && RightFirst == RightLast;
    }

    template< typename LeftIterator, typename RightIterator, typename BinaryPredicate = EqualTo >
    [[nodiscard]]
    constexpr LeftIterator
    Search(
        _In_ LeftIterator First,
        _In_ LeftIterator Last,
        _In_ RightIterator PatternFirst,
        _In_ RightIterator PatternLast,
        _In_ BinaryPredicate Predicate = {}
        )
    {
        for ( ;; ++First )
        {
            LeftIterator  Candidate = First;
            RightIterator Pattern   = PatternFirst;

            for ( ;; ++Candidate, ++Pattern )
            {
                if ( Pattern == PatternLast )
                {
                    return First;
                }

                if ( Candidate == Last )
                {
                    return Last;
                }

                if ( !Predicate( *Candidate, *Pattern ) )
                {
                    break;
                }
            }
        }
    }

    template< typename Iterator, typename BinaryPredicate = EqualTo >
    [[nodiscard]]
    constexpr Iterator
    AdjacentFind(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ BinaryPredicate Predicate = {}
        )
    {
        if ( First == Last )
        {
            return Last;
        }

        for ( Iterator Following = Std::Next( First ); Following != Last; ++First, ++Following )
        {
            if ( Predicate( *First, *Following ) )
            {
                return First;
            }
        }

        return Last;
    }

    template< typename LeftIterator, typename RightIterator, typename Compare = Less >
    [[nodiscard]]
    constexpr bool
    LexicographicalCompare(
        _In_ LeftIterator LeftFirst,
        _In_ LeftIterator LeftLast,
        _In_ RightIterator RightFirst,
        _In_ RightIterator RightLast,
        _In_ Compare Comparator = {}
        )
    {
        for ( ; LeftFirst != LeftLast && RightFirst != RightLast; ++LeftFirst, ++RightFirst )
        {
            if ( Comparator( *LeftFirst, *RightFirst ) )
            {
                return true;
            }

            if ( Comparator( *RightFirst, *LeftFirst ) )
            {
                return false;
            }
        }

        return LeftFirst == LeftLast && RightFirst != RightLast;
    }
}
