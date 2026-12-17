#pragma once

#include "Std/Algorithm/Modifying.h"

namespace Std
{
    template< typename Iterator, typename Compare = Less >
    constexpr bool
    NextPermutation(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        if ( First == Last )
        {
            return false;
        }

        Iterator Current = Last;

        if ( First == --Current )
        {
            return false;
        }

        for ( ;; )
        {
            Iterator Following = Current;

            if ( Comparator( *--Current, *Following ) )
            {
                Iterator Swapped = Last;

                while ( !Comparator( *Current, *--Swapped ) )
                {
                }

                IteratorSwap( Current, Swapped );
                Reverse( Following, Last );

                return true;
            }

            if ( Current == First )
            {
                Reverse( First, Last );
                return false;
            }
        }
    }

    template< typename Iterator, typename Compare = Less >
    constexpr bool
    PreviousPermutation(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        if ( First == Last )
        {
            return false;
        }

        Iterator Current = Last;

        if ( First == --Current )
        {
            return false;
        }

        for ( ;; )
        {
            Iterator Following = Current;

            if ( Comparator( *Following, *--Current ) )
            {
                Iterator Swapped = Last;

                while ( !Comparator( *--Swapped, *Current ) )
                {
                }

                IteratorSwap( Current, Swapped );
                Reverse( Following, Last );

                return true;
            }

            if ( Current == First )
            {
                Reverse( First, Last );
                return false;
            }
        }
    }
}
