#pragma once

#include "Crt/Core/Word.h"
#include "Std/Core/Concepts.h"
#include "Std/Core/Limits.h"
#include "Std/Numerics/Bit.h"

namespace Std
{
    [[nodiscard]]
    constexpr ULONG64
    MultiplyFull(
        _In_ ULONG64 Left,
        _In_ ULONG64 Right,
        _Out_ ULONG64& High
        ) noexcept
    {
        return Crt::MultiplyFull( Left, Right, High );
    }

    template< Integral Type >
    [[nodiscard]]
    constexpr bool
    CheckedAdd(
        _In_ Type Left,
        _In_ Type Right,
        _Out_ Type& Result
        ) noexcept
    {
        using UnsignedType = MakeUnsigned< Type >;

        if constexpr ( sizeof( Type ) <= 4 )
        {
            const LONG64 Sum = static_cast< LONG64 >( Left ) + static_cast< LONG64 >( Right );

            Result = static_cast< Type >( Sum );

            return Sum >= static_cast< LONG64 >( NumericLimits< Type >::Minimum() ) &&
                   Sum <= static_cast< LONG64 >( NumericLimits< Type >::Maximum() );
        }
        else if constexpr ( IsSigned< Type > )
        {
            const UnsignedType Sum = static_cast< UnsignedType >( Left ) + static_cast< UnsignedType >( Right );

            Result = static_cast< Type >( Sum );

            return ( ( static_cast< UnsignedType >( Left ) ^ Sum ) & ( static_cast< UnsignedType >( Right ) ^ Sum ) ) >>
                       63 ==
                   0;
        }
        else
        {
            Result = static_cast< Type >( Left + Right );

            return Result >= Left;
        }
    }

    template< Integral Type >
    [[nodiscard]]
    constexpr bool
    CheckedSubtract(
        _In_ Type Left,
        _In_ Type Right,
        _Out_ Type& Result
        ) noexcept
    {
        using UnsignedType = MakeUnsigned< Type >;

        if constexpr ( sizeof( Type ) <= 4 )
        {
            const LONG64 Difference = static_cast< LONG64 >( Left ) - static_cast< LONG64 >( Right );

            Result = static_cast< Type >( Difference );

            return Difference >= static_cast< LONG64 >( NumericLimits< Type >::Minimum() ) &&
                   Difference <= static_cast< LONG64 >( NumericLimits< Type >::Maximum() );
        }
        else if constexpr ( IsSigned< Type > )
        {
            const UnsignedType Difference = static_cast< UnsignedType >( Left ) - static_cast< UnsignedType >( Right );

            Result = static_cast< Type >( Difference );

            return ( ( static_cast< UnsignedType >( Left ) ^ static_cast< UnsignedType >( Right ) ) &
                       ( static_cast< UnsignedType >( Left ) ^ Difference ) ) >>
                       63 ==
                   0;
        }
        else
        {
            Result = static_cast< Type >( Left - Right );

            return Left >= Right;
        }
    }

    template< Integral Type >
    [[nodiscard]]
    constexpr bool
    CheckedMultiply(
        _In_ Type Left,
        _In_ Type Right,
        _Out_ Type& Result
        ) noexcept
    {
        if constexpr ( sizeof( Type ) <= 4 )
        {
            const LONG64 Product = static_cast< LONG64 >( Left ) * static_cast< LONG64 >( Right );

            Result = static_cast< Type >( Product );

            return Product >= static_cast< LONG64 >( NumericLimits< Type >::Minimum() ) &&
                   Product <= static_cast< LONG64 >( NumericLimits< Type >::Maximum() );
        }
        else if constexpr ( IsSigned< Type > )
        {
            const bool    LeftNegative  = Left < 0;
            const bool    RightNegative = Right < 0;
            const ULONG64 LeftMagnitude =
                LeftNegative ? 0 - static_cast< ULONG64 >( Left ) : static_cast< ULONG64 >( Left );
            const ULONG64 RightMagnitude =
                RightNegative ? 0 - static_cast< ULONG64 >( Right ) : static_cast< ULONG64 >( Right );
            ULONG64       High     = 0;
            const ULONG64 Low      = MultiplyFull( LeftMagnitude, RightMagnitude, High );
            const bool    Negative = LeftNegative != RightNegative;
            const ULONG64 Limit    = Negative ? 1ULL << 63 : ( 1ULL << 63 ) - 1;

            Result = static_cast< Type >( Negative ? 0 - Low : Low );

            return High == 0 && Low <= Limit;
        }
        else
        {
            ULONG64       High = 0;
            const ULONG64 Low  = MultiplyFull( Left, Right, High );

            Result = static_cast< Type >( Low );

            return High == 0;
        }
    }

    template< Integral Type >
    [[nodiscard]]
    constexpr Type
    SaturatingAdd(
        _In_ Type Left,
        _In_ Type Right
        ) noexcept
    {
        Type Result = 0;

        if ( CheckedAdd( Left, Right, Result ) )
        {
            return Result;
        }

        if constexpr ( IsSigned< Type > )
        {
            return Right < 0 ? NumericLimits< Type >::Minimum() : NumericLimits< Type >::Maximum();
        }
        else
        {
            return NumericLimits< Type >::Maximum();
        }
    }

    template< Integral Type >
    [[nodiscard]]
    constexpr Type
    SaturatingSubtract(
        _In_ Type Left,
        _In_ Type Right
        ) noexcept
    {
        Type Result = 0;

        if ( CheckedSubtract( Left, Right, Result ) )
        {
            return Result;
        }

        if constexpr ( IsSigned< Type > )
        {
            return Right > 0 ? NumericLimits< Type >::Minimum() : NumericLimits< Type >::Maximum();
        }
        else
        {
            return 0;
        }
    }

    template< Integral Type >
    [[nodiscard]]
    constexpr Type
    SaturatingMultiply(
        _In_ Type Left,
        _In_ Type Right
        ) noexcept
    {
        Type Result = 0;

        if ( CheckedMultiply( Left, Right, Result ) )
        {
            return Result;
        }

        if constexpr ( IsSigned< Type > )
        {
            return ( Left < 0 ) != ( Right < 0 ) ? NumericLimits< Type >::Minimum() : NumericLimits< Type >::Maximum();
        }
        else
        {
            return NumericLimits< Type >::Maximum();
        }
    }

    template< Integral To, Integral From >
    [[nodiscard]]
    constexpr bool
    CheckedCast(
        _In_ From Value,
        _Out_ To& Result
        ) noexcept
    {
        if constexpr ( IsSigned< From > && !IsSigned< To > )
        {
            if ( Value < 0 || static_cast< MakeUnsigned< From > >( Value ) > NumericLimits< To >::Maximum() )
            {
                return false;
            }
        }
        else if constexpr ( !IsSigned< From > && IsSigned< To > )
        {
            if ( Value > static_cast< MakeUnsigned< To > >( NumericLimits< To >::Maximum() ) )
            {
                return false;
            }
        }
        else if constexpr ( sizeof( To ) < sizeof( From ) )
        {
            if (
                Value < static_cast< From >( NumericLimits< To >::Minimum() ) ||
                Value > static_cast< From >( NumericLimits< To >::Maximum() )
               )
            {
                return false;
            }
        }

        Result = static_cast< To >( Value );

        return true;
    }

    template< UnsignedIntegral Type >
    [[nodiscard]]
    constexpr bool
    CheckedAlignUp(
        _In_ Type Value,
        _In_ Type Alignment,
        _Out_ Type& Result
        ) noexcept
    {
        Type Sum = 0;

        if ( !IsPowerOfTwo( Alignment ) || !CheckedAdd( Value, static_cast< Type >( Alignment - 1 ), Sum ) )
        {
            Result = 0;
            return false;
        }

        Result = AlignDown( Sum, Alignment );

        return true;
    }
}
