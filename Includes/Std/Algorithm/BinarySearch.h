#pragma once

#include "Std/Core/Functional.h"
#include "Std/Core/Iterator.h"
#include "Std/Core/Pair.h"

namespace Std
{
    template< typename Iterator, typename Type, typename Compare = Less >
    [[nodiscard]]
    constexpr Iterator
    LowerBound(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ const Type& Value,
        _In_ Compare Comparator = {}
        )
    {
        SSIZE_T Length = Distance( First, Last );

        while ( Length > 0 )
        {
            const SSIZE_T HalfLength = Length / 2;
            Iterator      Middle     = Std::Next( First, HalfLength );

            if ( Comparator( *Middle, Value ) )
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

    template< typename Iterator, typename Type, typename Compare = Less >
    [[nodiscard]]
    constexpr Iterator
    UpperBound(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ const Type& Value,
        _In_ Compare Comparator = {}
        )
    {
        SSIZE_T Length = Distance( First, Last );

        while ( Length > 0 )
        {
            const SSIZE_T HalfLength = Length / 2;
            Iterator      Middle     = Std::Next( First, HalfLength );

            if ( !Comparator( Value, *Middle ) )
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

    template< typename Iterator, typename Type, typename Compare = Less >
    [[nodiscard]]
    constexpr Pair< Iterator, Iterator >
    EqualRange(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ const Type& Value,
        _In_ Compare Comparator = {}
        )
    {
        Iterator Lower = LowerBound( First, Last, Value, Comparator );
        Iterator Upper = UpperBound( Lower, Last, Value, Comparator );

        return Pair< Iterator, Iterator >( Lower, Upper );
    }

    template< typename Iterator, typename Type, typename Compare = Less >
    [[nodiscard]]
    constexpr bool
    BinarySearch(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ const Type& Value,
        _In_ Compare Comparator = {}
        )
    {
        First = LowerBound( First, Last, Value, Comparator );

        return First != Last && !Comparator( Value, *First );
    }
}
