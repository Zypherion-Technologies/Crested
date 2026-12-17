#pragma once

#include "Std/Core/TypeTraits.h"

namespace Std
{
    template< typename Type >
    struct NumericLimits
    {
        static constexpr bool IsSpecialized = false;
    };

    template< typename Type >
    requires IsIntegral< Type >
    struct NumericLimits< Type >
    {
        static constexpr bool IsSpecialized = true;
        static constexpr bool IsSigned      = Std::IsSigned< Type >;
        static constexpr INT  Digits        = IsSame< RemoveConstVolatile< Type >, bool >
                                                  ? 1
                                                  : static_cast< INT >( sizeof( Type ) * 8 ) - ( IsSigned ? 1 : 0 );

        [[nodiscard]]
        static constexpr Type
        Minimum(
            VOID
            ) noexcept
        {
            if constexpr ( IsSigned )
            {
                return static_cast< Type >( -Maximum() - 1 );
            }
            else
            {
                return static_cast< Type >( 0 );
            }
        }

        [[nodiscard]]
        static constexpr Type
        Maximum(
            VOID
            ) noexcept
        {
            if constexpr ( IsSame< RemoveConstVolatile< Type >, bool > )
            {
                return true;
            }
            else if constexpr ( IsSigned )
            {
                return static_cast< Type >( static_cast< MakeUnsigned< Type > >( ~MakeUnsigned< Type >( 0 ) ) >> 1 );
            }
            else
            {
                return static_cast< Type >( ~static_cast< Type >( 0 ) );
            }
        }

        [[nodiscard]]
        static constexpr Type
        Lowest(
            VOID
            ) noexcept
        {
            return Minimum();
        }
    };

    template<>
    struct NumericLimits< float >
    {
        static constexpr bool IsSpecialized = true;
        static constexpr bool IsSigned      = true;
        static constexpr INT  Digits        = 24;

        [[nodiscard]]
        static constexpr float
        Minimum(
            VOID
            ) noexcept
        {
            return 1.175494351e-38F;
        }

        [[nodiscard]]
        static constexpr float
        Maximum(
            VOID
            ) noexcept
        {
            return 3.402823466e+38F;
        }

        [[nodiscard]]
        static constexpr float
        Lowest(
            VOID
            ) noexcept
        {
            return -Maximum();
        }

        [[nodiscard]]
        static constexpr float
        Epsilon(
            VOID
            ) noexcept
        {
            return 1.192092896e-07F;
        }
    };

    template<>
    struct NumericLimits< double >
    {
        static constexpr bool IsSpecialized = true;
        static constexpr bool IsSigned      = true;
        static constexpr INT  Digits        = 53;

        [[nodiscard]]
        static constexpr double
        Minimum(
            VOID
            ) noexcept
        {
            return 2.2250738585072014e-308;
        }

        [[nodiscard]]
        static constexpr double
        Maximum(
            VOID
            ) noexcept
        {
            return 1.7976931348623158e+308;
        }

        [[nodiscard]]
        static constexpr double
        Lowest(
            VOID
            ) noexcept
        {
            return -Maximum();
        }

        [[nodiscard]]
        static constexpr double
        Epsilon(
            VOID
            ) noexcept
        {
            return 2.2204460492503131e-016;
        }
    };
}
