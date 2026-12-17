#pragma once

#include "Crt/Core/Platform.h"

#if !defined( _INITIALIZER_LIST_ ) && !defined( _INITIALIZER_LIST )
#define _INITIALIZER_LIST_
#define _INITIALIZER_LIST

namespace std
{
    template< typename ElementType >
    class initializer_list
    {
    public:
        using value_type      = ElementType;
        using reference       = const ElementType&;
        using const_reference = const ElementType&;
        using size_type       = SIZE_T;
        using iterator        = const ElementType*;
        using const_iterator  = const ElementType*;

#if defined( CRT_COMPILER_GCC )
        constexpr initializer_list(
            VOID
            ) noexcept :
            Elements( nullptr ),
            Length( 0 )
        {
        }

        [[nodiscard]]
        constexpr const ElementType*
        begin(
            VOID
            ) const noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        constexpr const ElementType*
        end(
            VOID
            ) const noexcept
        {
            return Elements + Length;
        }

        [[nodiscard]]
        constexpr SIZE_T
        size(
            VOID
            ) const noexcept
        {
            return Length;
        }

    private:
        const ElementType* Elements;
        SIZE_T             Length;
#else
        constexpr initializer_list(
            VOID
            ) noexcept :
            First( nullptr ),
            Last( nullptr )
        {
        }

        constexpr initializer_list(
            _In_ const ElementType* FirstElement,
            _In_ const ElementType* LastElement
            ) noexcept :
            First( FirstElement ),
            Last( LastElement )
        {
        }

        [[nodiscard]]
        constexpr const ElementType*
        begin(
            VOID
            ) const noexcept
        {
            return First;
        }

        [[nodiscard]]
        constexpr const ElementType*
        end(
            VOID
            ) const noexcept
        {
            return Last;
        }

        [[nodiscard]]
        constexpr SIZE_T
        size(
            VOID
            ) const noexcept
        {
            return static_cast< SIZE_T >( Last - First );
        }

    private:
        const ElementType* First;
        const ElementType* Last;
#endif
    };
}

#endif

namespace Std
{
    template< typename ElementType >
    using InitializerList = std::initializer_list< ElementType >;
}
