#pragma once

#include "Crt/Security/Hardening.h"
#include "Std/Algorithm/Modifying.h"

namespace Std
{
    template< typename Type, SIZE_T ElementCount >
    struct Array
    {
        Type Elements[ ElementCount == 0 ? 1 : ElementCount ];

        [[nodiscard]]
        constexpr Type&
        operator[](
            _In_ SIZE_T Index
            ) noexcept
        {
            if ( !CRT_CHECK_RANGE( Index < ElementCount ) )
            {
                return Crt::RangeSubstitute< Type >();
            }

            return Elements[ Index ];
        }

        [[nodiscard]]
        constexpr const Type&
        operator[](
            _In_ SIZE_T Index
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( Index < ElementCount ) )
            {
                return Crt::RangeSubstitute< const Type >();
            }

            return Elements[ Index ];
        }

        [[nodiscard]]
        constexpr Type&
        Front(
            VOID
            ) noexcept
        {
            static_assert( ElementCount != 0, "An empty array has no elements." );

            return Elements[ 0 ];
        }

        [[nodiscard]]
        constexpr const Type&
        Front(
            VOID
            ) const noexcept
        {
            static_assert( ElementCount != 0, "An empty array has no elements." );

            return Elements[ 0 ];
        }

        [[nodiscard]]
        constexpr Type&
        Back(
            VOID
            ) noexcept
        {
            static_assert( ElementCount != 0, "An empty array has no elements." );

            return Elements[ ElementCount - 1 ];
        }

        [[nodiscard]]
        constexpr const Type&
        Back(
            VOID
            ) const noexcept
        {
            static_assert( ElementCount != 0, "An empty array has no elements." );

            return Elements[ ElementCount - 1 ];
        }

        [[nodiscard]]
        constexpr Type*
        Data(
            VOID
            ) noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        constexpr const Type*
        Data(
            VOID
            ) const noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        static constexpr SIZE_T
        Size(
            VOID
            ) noexcept
        {
            return ElementCount;
        }

        [[nodiscard]]
        static constexpr bool
        IsEmpty(
            VOID
            ) noexcept
        {
            return ElementCount == 0;
        }

        constexpr VOID
        Fill(
            _In_ const Type& Value
            )
        {
            Std::Fill( begin(), end(), Value );
        }

        [[nodiscard]]
        constexpr Type*
        begin(
            VOID
            ) noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        constexpr const Type*
        begin(
            VOID
            ) const noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        constexpr Type*
        end(
            VOID
            ) noexcept
        {
            return Elements + ElementCount;
        }

        [[nodiscard]]
        constexpr const Type*
        end(
            VOID
            ) const noexcept
        {
            return Elements + ElementCount;
        }
    };

    template< typename Type, typename... Rest >
    Array(
        Type,
        Rest...
        ) -> Array< Type, 1 + sizeof...( Rest ) >;

    template< typename Type, SIZE_T ElementCount >
    [[nodiscard]]
    constexpr bool
    operator==(
        _In_ const Array< Type, ElementCount >& Left,
        _In_ const Array< Type, ElementCount >& Right
        )
    {
        return Equal( Left.begin(), Left.end(), Right.begin(), Right.end() );
    }
}
