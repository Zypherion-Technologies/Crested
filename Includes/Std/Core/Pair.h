#pragma once

#include "Std/Core/Utility.h"

namespace Std
{
    template< typename FirstType, typename SecondType >
    struct Pair
    {
        FirstType  First;
        SecondType Second;

        constexpr Pair(
            VOID
            ) :
            First(),
            Second()
        {
        }

        constexpr Pair(
            _In_ const FirstType& FirstValue,
            _In_ const SecondType& SecondValue
            ) :
            First( FirstValue ),
            Second( SecondValue )
        {
        }

        template< typename OtherFirst, typename OtherSecond >
        requires IsConstructible< FirstType, OtherFirst&& > && IsConstructible< SecondType, OtherSecond&& >
        constexpr Pair(
            _In_ OtherFirst&& FirstValue,
            _In_ OtherSecond&& SecondValue
            ) :
            First( Forward< OtherFirst >( FirstValue ) ),
            Second( Forward< OtherSecond >( SecondValue ) )
        {
        }

        constexpr VOID
        Swap(
            _Inout_ Pair& Other
            )
        {
            Std::Swap( First, Other.First );
            Std::Swap( Second, Other.Second );
        }
    };

    template< typename FirstType, typename SecondType >
    Pair(
        FirstType,
        SecondType
        ) -> Pair< FirstType, SecondType >;

    template< typename FirstType, typename SecondType >
    [[nodiscard]]
    constexpr bool
    operator==(
        _In_ const Pair< FirstType, SecondType >& Left,
        _In_ const Pair< FirstType, SecondType >& Right
        )
    {
        return Left.First == Right.First && Left.Second == Right.Second;
    }

    template< typename FirstType, typename SecondType >
    [[nodiscard]]
    constexpr bool
    operator<(
        _In_ const Pair< FirstType, SecondType >& Left,
        _In_ const Pair< FirstType, SecondType >& Right
        )
    {
        if ( Left.First < Right.First )
        {
            return true;
        }

        if ( Right.First < Left.First )
        {
            return false;
        }

        return Left.Second < Right.Second;
    }
}
