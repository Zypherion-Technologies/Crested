#pragma once

#include "Std/Algorithm/Heap.h"
#include "Std/Algorithm/Merge.h"
#include "Std/Memory/Allocator.h"
#include "Std/Memory/Memory.h"

namespace Std::Internal
{
    inline constexpr SSIZE_T InsertionSortThreshold = 16;
    inline constexpr SSIZE_T StableSortThreshold    = 15;

    [[nodiscard]]
    constexpr SSIZE_T
    FloorLog2(
        _In_ SSIZE_T Value
        )
    {
        SSIZE_T Result = 0;

        while ( Value > 1 )
        {
            Value >>= 1;
            Result++;
        }

        return Result;
    }

    template< typename Iterator, typename Compare >
    constexpr VOID
    InsertionSort(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare& Comparator
        )
    {
        if ( First == Last )
        {
            return;
        }

        for ( Iterator Current = Std::Next( First ); Current != Last; ++Current )
        {
            IteratorValue< Iterator > Value = Std::Move( *Current );
            Iterator                  Hole  = Current;

            while ( Hole != First )
            {
                Iterator Previous = Std::Previous( Hole );

                if ( !Comparator( Value, *Previous ) )
                {
                    break;
                }

                *Hole = Std::Move( *Previous );
                Hole  = Previous;
            }

            *Hole = Std::Move( Value );
        }
    }

    template< typename Iterator, typename Compare >
    constexpr VOID
    MoveMedianToFirst(
        _In_ Iterator Result,
        _In_ Iterator Left,
        _In_ Iterator Middle,
        _In_ Iterator Right,
        _In_ Compare& Comparator
        )
    {
        if ( Comparator( *Left, *Middle ) )
        {
            if ( Comparator( *Middle, *Right ) )
            {
                IteratorSwap( Result, Middle );
            }
            else if ( Comparator( *Left, *Right ) )
            {
                IteratorSwap( Result, Right );
            }
            else
            {
                IteratorSwap( Result, Left );
            }
        }
        else if ( Comparator( *Left, *Right ) )
        {
            IteratorSwap( Result, Left );
        }
        else if ( Comparator( *Middle, *Right ) )
        {
            IteratorSwap( Result, Right );
        }
        else
        {
            IteratorSwap( Result, Middle );
        }
    }

    template< typename Iterator, typename Compare >
    constexpr Iterator
    UnguardedPartition(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Iterator Pivot,
        _In_ Compare& Comparator
        )
    {
        for ( ;; )
        {
            while ( First < Last && Comparator( *First, *Pivot ) )
            {
                ++First;
            }

            --Last;

            while ( First < Last && Comparator( *Pivot, *Last ) )
            {
                --Last;
            }

            if ( !( First < Last ) )
            {
                return First;
            }

            IteratorSwap( First, Last );
            ++First;
        }
    }

    template< typename Iterator, typename Compare >
    constexpr Iterator
    PartitionAroundMedian(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare& Comparator
        )
    {
        Iterator Middle = First + ( Last - First ) / 2;

        MoveMedianToFirst( First, First + 1, Middle, Last - 1, Comparator );

        return UnguardedPartition( First + 1, Last, First, Comparator );
    }

    template< typename Iterator, typename Compare >
    constexpr VOID
    HeapSelect(
        _In_ Iterator First,
        _In_ Iterator Middle,
        _In_ Iterator Last,
        _In_ Compare& Comparator
        )
    {
        MakeHeap( First, Middle, Comparator );

        for ( Iterator Current = Middle; Current < Last; ++Current )
        {
            if ( Comparator( *Current, *First ) )
            {
                PopHeapInto( First, Middle, Current, Comparator );
            }
        }
    }

    template< typename Iterator, typename Compare >
    constexpr VOID
    IntroSortLoop(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ SSIZE_T DepthLimit,
        _In_ Compare& Comparator
        )
    {
        while ( Last - First > InsertionSortThreshold )
        {
            if ( DepthLimit == 0 )
            {
                HeapSelect( First, Last, Last, Comparator );
                SortHeap( First, Last, Comparator );
                return;
            }

            DepthLimit--;

            Iterator Cut = PartitionAroundMedian( First, Last, Comparator );

            IntroSortLoop( Cut, Last, DepthLimit, Comparator );

            Last = Cut;
        }
    }

    template< typename Iterator, typename Compare >
    constexpr VOID
    IntroSelect(
        _In_ Iterator First,
        _In_ Iterator Nth,
        _In_ Iterator Last,
        _In_ SSIZE_T DepthLimit,
        _In_ Compare& Comparator
        )
    {
        while ( Last - First > 3 )
        {
            if ( DepthLimit == 0 )
            {
                HeapSelect( First, Nth + 1, Last, Comparator );
                IteratorSwap( First, Nth );
                return;
            }

            DepthLimit--;

            Iterator Cut = PartitionAroundMedian( First, Last, Comparator );

            if ( Cut <= Nth )
            {
                First = Cut;
            }
            else
            {
                Last = Cut;
            }
        }

        InsertionSort( First, Last, Comparator );
    }

    template< typename Iterator, typename Compare >
    constexpr VOID
    StableSortRange(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare& Comparator
        )
    {
        if ( Last - First < StableSortThreshold )
        {
            InsertionSort( First, Last, Comparator );
            return;
        }

        Iterator Middle = First + ( Last - First ) / 2;

        StableSortRange( First, Middle, Comparator );
        StableSortRange( Middle, Last, Comparator );

        MergeWithoutBuffer( First, Middle, Last, Middle - First, Last - Middle, Comparator );
    }

    template< typename Iterator, typename ValueType, typename Compare >
    VOID
    MergeWithBuffer(
        _In_ Iterator First,
        _In_ Iterator Middle,
        _In_ Iterator Last,
        _Out_ ValueType* Buffer,
        _In_ Compare& Comparator
        )
    {
        const SIZE_T Count = static_cast< SIZE_T >( Middle - First );
        ValueType*   Left  = Buffer;
        ValueType*   End   = Buffer + Count;
        Iterator     Right = Middle;
        Iterator     Out   = First;

        for ( Iterator Source = First; Source != Middle; ++Source )
        {
            ConstructAt( Buffer + ( Source - First ), Std::Move( *Source ) );
        }

        while ( Left != End && Right != Last )
        {
            if ( Comparator( *Right, *Left ) )
            {
                *Out = Std::Move( *Right );
                ++Right;
            }
            else
            {
                *Out = Std::Move( *Left );
                ++Left;
            }

            ++Out;
        }

        for ( ; Left != End; ++Left, ++Out )
        {
            *Out = Std::Move( *Left );
        }

        Destroy( Buffer, Count );
    }

    template< typename Iterator, typename ValueType, typename Compare >
    VOID
    StableSortWithBuffer(
        _In_ Iterator First,
        _In_ Iterator Last,
        _Inout_ ValueType* Buffer,
        _In_ Compare& Comparator
        )
    {
        if ( Last - First < StableSortThreshold )
        {
            InsertionSort( First, Last, Comparator );
            return;
        }

        Iterator Middle = First + ( Last - First ) / 2;

        StableSortWithBuffer( First, Middle, Buffer, Comparator );
        StableSortWithBuffer( Middle, Last, Buffer, Comparator );

        if ( Comparator( *Middle, *( Middle - 1 ) ) )
        {
            MergeWithBuffer( First, Middle, Last, Buffer, Comparator );
        }
    }
}

namespace Std
{
    template< typename Iterator, typename Compare = Less >
    constexpr VOID
    Sort(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        if ( Last - First < 2 )
        {
            return;
        }

        Internal::IntroSortLoop( First, Last, 2 * Internal::FloorLog2( Last - First ), Comparator );
        Internal::InsertionSort( First, Last, Comparator );
    }

    template< typename Iterator, typename Compare = Less >
    constexpr VOID
    StableSort(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        using ValueType = RemoveConstVolatileReference< decltype( *First ) >;

        if ( !IsConstantEvaluated() && Last - First >= Internal::StableSortThreshold )
        {
            const SIZE_T BufferCount = static_cast< SIZE_T >( Last - First ) / 2 + 1;
            ValueType*   Buffer      = Allocator< ValueType >::Allocate( BufferCount );

            if ( Buffer != nullptr )
            {
                Internal::StableSortWithBuffer( First, Last, Buffer, Comparator );
                Allocator< ValueType >::Deallocate( Buffer, BufferCount );
                return;
            }
        }

        Internal::StableSortRange( First, Last, Comparator );
    }

    template< typename Iterator, typename Compare = Less >
    constexpr VOID
    PartialSort(
        _In_ Iterator First,
        _In_ Iterator Middle,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        Internal::HeapSelect( First, Middle, Last, Comparator );
        SortHeap( First, Middle, Comparator );
    }

    template< typename Iterator, typename Compare = Less >
    constexpr VOID
    NthElement(
        _In_ Iterator First,
        _In_ Iterator Nth,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        if ( First == Last || Nth == Last )
        {
            return;
        }

        Internal::IntroSelect( First, Nth, Last, 2 * Internal::FloorLog2( Last - First ), Comparator );
    }

    template< typename Iterator, typename Compare = Less >
    [[nodiscard]]
    constexpr Iterator
    IsSortedUntil(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        if ( First == Last )
        {
            return Last;
        }

        for ( Iterator Following = Std::Next( First ); Following != Last; ++First, ++Following )
        {
            if ( Comparator( *Following, *First ) )
            {
                return Following;
            }
        }

        return Last;
    }

    template< typename Iterator, typename Compare = Less >
    [[nodiscard]]
    constexpr bool
    IsSorted(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        return IsSortedUntil( First, Last, Comparator ) == Last;
    }
}
