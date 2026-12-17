#pragma once

#include "Std/Algorithm/Modifying.h"

namespace Std::Internal
{
    template< typename Iterator, typename Predicate >
    constexpr Iterator
    StablePartitionRange(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate& Condition,
        _In_ SSIZE_T Length
        )
    {
        if ( Length == 0 )
        {
            return First;
        }

        if ( Length == 1 )
        {
            return Condition( *First ) ? Std::Next( First ) : First;
        }

        const SSIZE_T HalfLength = Length / 2;
        Iterator      Middle     = Std::Next( First, HalfLength );
        Iterator      LeftSplit  = StablePartitionRange( First, Middle, Condition, HalfLength );
        Iterator      RightSplit = StablePartitionRange( Middle, Last, Condition, Length - HalfLength );

        return Rotate( LeftSplit, Middle, RightSplit );
    }
}

namespace Std
{
    template< typename Iterator, typename Predicate >
    [[nodiscard]]
    constexpr bool
    IsPartitioned(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        First = FindIfNot( First, Last, Condition );

        return NoneOf( First, Last, Condition );
    }

    template< typename Iterator, typename Predicate >
    constexpr Iterator
    Partition(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        First = FindIfNot( First, Last, Condition );

        if ( First == Last )
        {
            return First;
        }

        for ( Iterator Current = Std::Next( First ); Current != Last; ++Current )
        {
            if ( Condition( *Current ) )
            {
                IteratorSwap( Current, First );
                ++First;
            }
        }

        return First;
    }

    template< typename Iterator, typename Predicate >
    constexpr Iterator
    StablePartition(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        return Internal::StablePartitionRange( First, Last, Condition, Distance( First, Last ) );
    }

    template< typename Iterator, typename Predicate >
    [[nodiscard]]
    constexpr Iterator
    PartitionPoint(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Predicate Condition
        )
    {
        SSIZE_T Length = Distance( First, Last );

        while ( Length > 0 )
        {
            const SSIZE_T HalfLength = Length / 2;
            Iterator      Middle     = Std::Next( First, HalfLength );

            if ( Condition( *Middle ) )
            {
                First   = Std::Next( Middle );
                Length -= HalfLength + 1;
            }
            else
            {
                Length = HalfLength;
            }
        }

        return First;
    }
}
