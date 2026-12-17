#pragma once

#include "Crt/Security/Hardening.h"
#include "Std/Core/Functional.h"
#include "Std/Core/InitializerList.h"

namespace Std
{
    template< typename Type, typename Compare = Less >
    [[nodiscard]]
    constexpr const Type&
    Minimum(
        _In_ const Type& Left,
        _In_ const Type& Right,
        _In_ Compare Comparator = {}
        )
    {
        return Comparator( Right, Left ) ? Right : Left;
    }

    template< typename Type, typename Compare = Less >
    [[nodiscard]]
    constexpr const Type&
    Maximum(
        _In_ const Type& Left,
        _In_ const Type& Right,
        _In_ Compare Comparator = {}
        )
    {
        return Comparator( Left, Right ) ? Right : Left;
    }

    template< typename Type, typename Compare = Less >
    [[nodiscard]]
    constexpr const Type&
    Clamp(
        _In_ const Type& Value,
        _In_ const Type& Low,
        _In_ const Type& High,
        _In_ Compare Comparator = {}
        )
    {
        if ( Comparator( Value, Low ) )
        {
            return Low;
        }

        if ( Comparator( High, Value ) )
        {
            return High;
        }

        return Value;
    }

    template< typename Iterator, typename Compare = Less >
    [[nodiscard]]
    constexpr Iterator
    MinimumElement(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        if ( First == Last )
        {
            return Last;
        }

        Iterator Smallest = First;

        while ( ++First != Last )
        {
            if ( Comparator( *First, *Smallest ) )
            {
                Smallest = First;
            }
        }

        return Smallest;
    }

    template< typename Iterator, typename Compare = Less >
    [[nodiscard]]
    constexpr Iterator
    MaximumElement(
        _In_ Iterator First,
        _In_ Iterator Last,
        _In_ Compare Comparator = {}
        )
    {
        if ( First == Last )
        {
            return Last;
        }

        Iterator Largest = First;

        while ( ++First != Last )
        {
            if ( Comparator( *Largest, *First ) )
            {
                Largest = First;
            }
        }

        return Largest;
    }

    template< typename Type, typename Compare = Less >
    [[nodiscard]]
    constexpr Type
    Minimum(
        _In_ InitializerList< Type > Values,
        _In_ Compare Comparator = {}
        )
    {
        if ( !CRT_CHECK_RANGE( Values.size() != 0 ) )
        {
            return Crt::RangeSubstitute< Type >();
        }

        return *MinimumElement( Values.begin(), Values.end(), Comparator );
    }

    template< typename Type, typename Compare = Less >
    [[nodiscard]]
    constexpr Type
    Maximum(
        _In_ InitializerList< Type > Values,
        _In_ Compare Comparator = {}
        )
    {
        if ( !CRT_CHECK_RANGE( Values.size() != 0 ) )
        {
            return Crt::RangeSubstitute< Type >();
        }

        return *MaximumElement( Values.begin(), Values.end(), Comparator );
    }
}
