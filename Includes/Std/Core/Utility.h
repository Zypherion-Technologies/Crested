#pragma once

#include "Std/Core/TypeTraits.h"

namespace Std
{
    template< typename Type >
    [[nodiscard]]
    constexpr RemoveReference< Type >&&
    Move(
        _In_ Type&& Value
        ) noexcept
    {
        return static_cast< RemoveReference< Type >&& >( Value );
    }

    template< typename Type >
    [[nodiscard]]
    constexpr Type&&
    Forward(
        _In_ RemoveReference< Type >& Value
        ) noexcept
    {
        return static_cast< Type&& >( Value );
    }

    template< typename Type >
    [[nodiscard]]
    constexpr Type&&
    Forward(
        _In_ RemoveReference< Type >&& Value
        ) noexcept
    {
        static_assert( !IsLvalueReference< Type >, "An rvalue cannot be forwarded as an lvalue." );

        return static_cast< Type&& >( Value );
    }

    template< typename Type >
    [[nodiscard]]
    constexpr Type*
    AddressOf(
        _In_ Type& Value
        ) noexcept
    {
        return __builtin_addressof( Value );
    }

    template< typename Type >
    const Type*
    AddressOf(
        _In_ const Type&& Value
        ) = delete;

    template< typename Type >
    [[nodiscard]]
    constexpr const Type&
    AsConst(
        _In_ Type& Value
        ) noexcept
    {
        return Value;
    }

    template< typename Type >
        requires IsMoveConstructible< Type > && IsMoveAssignable< Type >
    constexpr VOID
    Swap(
        _Inout_ Type& Left,
        _Inout_ Type& Right
        ) noexcept( IsNothrowMoveConstructible< Type > )
    {
        Type Temporary = Move( Left );

        Left  = Move( Right );
        Right = Move( Temporary );
    }

    template< typename Type, typename Replacement = Type >
    constexpr Type
    Exchange(
        _Inout_ Type& Target,
        _In_ Replacement&& Value
        )
    {
        Type Previous = Move( Target );

        Target = Forward< Replacement >( Value );

        return Previous;
    }

    template< typename Iterator >
    constexpr VOID
    IteratorSwap(
        _In_ Iterator Left,
        _In_ Iterator Right
        )
    {
        Swap( *Left, *Right );
    }

    template< typename EnumType >
    requires( IsEnum< EnumType > )
    [[nodiscard]]
    constexpr UnderlyingType< EnumType >
    ToUnderlying(
        _In_ EnumType Value
        ) noexcept
    {
        return static_cast< UnderlyingType< EnumType > >( Value );
    }

    struct InPlaceTag
    {
        explicit InPlaceTag(
            VOID
            ) = default;
    };

    inline constexpr InPlaceTag InPlace{};
}
