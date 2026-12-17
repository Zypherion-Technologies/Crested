#pragma once

#include "Std/Core/Utility.h"

namespace Std
{
    struct Less
    {
        template< typename Left, typename Right >
        [[nodiscard]]
        constexpr bool
        operator()(
            _In_ const Left& LeftValue,
            _In_ const Right& RightValue
            ) const
        {
            return LeftValue < RightValue;
        }
    };

    struct Greater
    {
        template< typename Left, typename Right >
        [[nodiscard]]
        constexpr bool
        operator()(
            _In_ const Left& LeftValue,
            _In_ const Right& RightValue
            ) const
        {
            return RightValue < LeftValue;
        }
    };

    struct LessEqual
    {
        template< typename Left, typename Right >
        [[nodiscard]]
        constexpr bool
        operator()(
            _In_ const Left& LeftValue,
            _In_ const Right& RightValue
            ) const
        {
            return !( RightValue < LeftValue );
        }
    };

    struct GreaterEqual
    {
        template< typename Left, typename Right >
        [[nodiscard]]
        constexpr bool
        operator()(
            _In_ const Left& LeftValue,
            _In_ const Right& RightValue
            ) const
        {
            return !( LeftValue < RightValue );
        }
    };

    struct EqualTo
    {
        template< typename Left, typename Right >
        [[nodiscard]]
        constexpr bool
        operator()(
            _In_ const Left& LeftValue,
            _In_ const Right& RightValue
            ) const
        {
            return LeftValue == RightValue;
        }
    };

    struct NotEqualTo
    {
        template< typename Left, typename Right >
        [[nodiscard]]
        constexpr bool
        operator()(
            _In_ const Left& LeftValue,
            _In_ const Right& RightValue
            ) const
        {
            return !( LeftValue == RightValue );
        }
    };

    struct Plus
    {
        template< typename Left, typename Right >
        [[nodiscard]]
        constexpr auto
        operator()(
            _In_ const Left& LeftValue,
            _In_ const Right& RightValue
            ) const
        {
            return LeftValue + RightValue;
        }
    };

    struct Multiplies
    {
        template< typename Left, typename Right >
        [[nodiscard]]
        constexpr auto
        operator()(
            _In_ const Left& LeftValue,
            _In_ const Right& RightValue
            ) const
        {
            return LeftValue * RightValue;
        }
    };

    struct Identity
    {
        template< typename Type >
        [[nodiscard]]
        constexpr Type&&
        operator()(
            _In_ Type&& Value
            ) const noexcept
        {
            return Forward< Type >( Value );
        }
    };
}
