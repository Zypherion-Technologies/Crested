#pragma once

#include "Std/Algorithm/BinarySearch.h"
#include "Std/Algorithm/Modifying.h"

namespace Std::Internal
{
    template< typename Iterator, typename Compare >
    constexpr VOID
    MergeWithoutBuffer(
        _In_ Iterator First,
        _In_ Iterator Middle,
        _In_ Iterator Last,
        _In_ SSIZE_T LeftLength,
        _In_ SSIZE_T RightLength,
        _In_ Compare& Comparator
        )
    {
        if ( LeftLength == 0 || RightLength == 0 )
        {
            return;
        }

        if ( LeftLength + RightLength == 2 )
        {
            if ( Comparator( *Middle, *First ) )
            {
                IteratorSwap( First, Middle );
            }

            return;
        }

        Iterator FirstCut       = First;
        Iterator SecondCut      = Middle;
        SSIZE_T  LeftCutLength  = 0;
        SSIZE_T  RightCutLength = 0;

        if ( LeftLength > RightLength )
        {
            LeftCutLength  = LeftLength / 2;
            FirstCut       = Std::Next( FirstCut, LeftCutLength );
            SecondCut      = LowerBound( Middle, Last, *FirstCut, Comparator );
            RightCutLength = Distance( Middle, SecondCut );
        }
        else
        {
            RightCutLength = RightLength / 2;
            SecondCut      = Std::Next( SecondCut, RightCutLength );
            FirstCut       = UpperBound( First, Middle, *SecondCut, Comparator );
            LeftCutLength  = Distance( First, FirstCut );
        }

        Iterator NewMiddle = Rotate( FirstCut, Middle, SecondCut );

        MergeWithoutBuffer( First, FirstCut, NewMiddle, LeftCutLength, RightCutLength, Comparator );
        MergeWithoutBuffer(
            NewMiddle,
            SecondCut,
            Last,
            LeftLength - LeftCutLength,
            RightLength - RightCutLength,
            Comparator
        );
    }
}

namespace Std
{
    template< typename LeftIterator, typename RightIterator, typename OutputIterator, typename Compare = Less >
    constexpr OutputIterator
    Merge(
        _In_ LeftIterator LeftFirst,
        _In_ LeftIterator LeftLast,
        _In_ RightIterator RightFirst,
        _In_ RightIterator RightLast,
        _In_ OutputIterator Destination,
        _In_ Compare Comparator = {}
        )
    {
        while ( LeftFirst != LeftLast && RightFirst != RightLast )
        {
            if ( Comparator( *RightFirst, *LeftFirst ) )
            {
                *Destination = *RightFirst;
                ++RightFirst;
            }
            else
            {
                *Destination = *LeftFirst;
                ++LeftFirst;
            }

            ++Destination;
        }

        Destination = Copy( LeftFirst, LeftLast, Destination );

        return Copy( RightFirst, RightLast, Destination );
    }

    template< typename Iterator, typename Compare = Less >
    constexpr VOID
    InplaceMerge(
        _In_ Iterator First,
        _In_ Iterator Middle,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        Internal::MergeWithoutBuffer(
            First,
            Middle,
            Last,
            Distance( First, Middle ),
            Distance( Middle, Last ),
            Comparator
        );
    }
}
