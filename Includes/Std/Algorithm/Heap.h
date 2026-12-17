#pragma once

#include "Std/Core/Functional.h"
#include "Std/Core/Iterator.h"

namespace Std::Internal
{
    template< typename Iterator, typename Type, typename Compare >
    constexpr VOID
    PushHeapHole(
        _In_ Iterator First,
        _In_ SSIZE_T HoleIndex,
        _In_ SSIZE_T TopIndex,
        _In_ Type&& Value,
        _In_ Compare& Comparator
        )
    {
        SSIZE_T ParentIndex = ( HoleIndex - 1 ) / 2;

        while ( HoleIndex > TopIndex && Comparator( First[ ParentIndex ], Value ) )
        {
            First[ HoleIndex ] = Std::Move( First[ ParentIndex ] );
            HoleIndex          = ParentIndex;
            ParentIndex        = ( HoleIndex - 1 ) / 2;
        }

        First[ HoleIndex ] = Std::Move( Value );
    }

    template< typename Iterator, typename Type, typename Compare >
    constexpr VOID
    AdjustHeap(
        _In_ Iterator First,
        _In_ SSIZE_T HoleIndex,
        _In_ SSIZE_T Length,
        _In_ Type&& Value,
        _In_ Compare& Comparator
        )
    {
        const SSIZE_T TopIndex   = HoleIndex;
        SSIZE_T       ChildIndex = HoleIndex;

        while ( ChildIndex < ( Length - 1 ) / 2 )
        {
            ChildIndex = 2 * ( ChildIndex + 1 );

            if ( Comparator( First[ ChildIndex ], First[ ChildIndex - 1 ] ) )
            {
                ChildIndex--;
            }

            First[ HoleIndex ] = Std::Move( First[ ChildIndex ] );
            HoleIndex          = ChildIndex;
        }

        if ( ( Length & 1 ) == 0 && ChildIndex == ( Length - 2 ) / 2 )
        {
            ChildIndex         = 2 * ( ChildIndex + 1 );
            First[ HoleIndex ] = Std::Move( First[ ChildIndex - 1 ] );
            HoleIndex          = ChildIndex - 1;
        }

        PushHeapHole( First, HoleIndex, TopIndex, Std::Move( Value ), Comparator );
    }

    template< typename Iterator, typename Compare >
    constexpr VOID
    PopHeapInto(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Iterator Result,
        _In_ Compare& Comparator
        )
    {
        IteratorValue< Iterator > Value = Std::Move( *Result );

        *Result = Std::Move( *First );

        AdjustHeap( First, 0, Last - First, Std::Move( Value ), Comparator );
    }
}

namespace Std
{
    template< typename Iterator, typename Compare = Less >
    constexpr VOID
    PushHeap(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        if ( Last - First < 2 )
        {
            return;
        }

        IteratorValue< Iterator > Value = Std::Move( *( Last - 1 ) );

        Internal::PushHeapHole( First, ( Last - First ) - 1, 0, Std::Move( Value ), Comparator );
    }

    template< typename Iterator, typename Compare = Less >
    constexpr VOID
    PopHeap(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        if ( Last - First > 1 )
        {
            --Last;
            Internal::PopHeapInto( First, Last, Last, Comparator );
        }
    }

    template< typename Iterator, typename Compare = Less >
    constexpr VOID
    MakeHeap(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        const SSIZE_T Length = Last - First;

        if ( Length < 2 )
        {
            return;
        }

        for ( SSIZE_T ParentIndex = ( Length - 2 ) / 2;; ParentIndex-- )
        {
            IteratorValue< Iterator > Value = Std::Move( First[ ParentIndex ] );

            Internal::AdjustHeap( First, ParentIndex, Length, Std::Move( Value ), Comparator );

            if ( ParentIndex == 0 )
            {
                return;
            }
        }
    }

    template< typename Iterator, typename Compare = Less >
    constexpr VOID
    SortHeap(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        while ( Last - First > 1 )
        {
            --Last;
            Internal::PopHeapInto( First, Last, Last, Comparator );
        }
    }

    template< typename Iterator, typename Compare = Less >
    [[nodiscard]]
    constexpr Iterator
    IsHeapUntil(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        const SSIZE_T Length = Last - First;

        for ( SSIZE_T ChildIndex = 1; ChildIndex < Length; ChildIndex++ )
        {
            if ( Comparator( First[ ( ChildIndex - 1 ) / 2 ], First[ ChildIndex ] ) )
            {
                return First + ChildIndex;
            }
        }

        return Last;
    }

    template< typename Iterator, typename Compare = Less >
    [[nodiscard]]
    constexpr bool
    IsHeap(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        return IsHeapUntil( First, Last, Comparator ) == Last;
    }
}
