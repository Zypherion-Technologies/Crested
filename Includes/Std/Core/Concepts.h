#pragma once

#include "Std/Core/TypeTraits.h"

namespace Std
{
    template< typename Left, typename Right >
    concept SameAs = IsSame< Left, Right > && IsSame< Right, Left >;

    template< typename Derived, typename Base >
    concept DerivedFrom = IsBaseOf< Base, Derived > && IsConvertible< const volatile Derived*, const volatile Base* >;

    template< typename Source, typename Target >
    concept ConvertibleTo =
        IsConvertible< Source, Target > && requires { static_cast< Target >( DeclareValue< Source >() ); };

    template< typename Type >
    concept Integral = IsIntegral< Type >;

    template< typename Type >
    concept SignedIntegral = Integral< Type > && IsSigned< Type >;

    template< typename Type >
    concept UnsignedIntegral = Integral< Type > && !IsSigned< Type >;

    template< typename Type >
    concept FloatingPoint = IsFloatingPoint< Type >;

    template< typename Type >
    concept Arithmetic = IsArithmetic< Type >;

    template< typename Type >
    concept TriviallyCopyable = IsTriviallyCopyable< Type >;

    template< typename Iterator >
    concept RandomAccessIterator = requires( Iterator Position, SSIZE_T Offset ) {
        {
            *Position
        };
        {
            Position + Offset
        } -> SameAs< Iterator >;
        {
            Position - Position
        };
        {
            Position < Position
        } -> ConvertibleTo< bool >;
        {
            Position[ Offset ]
        };
    };

    template< typename Iterator >
    concept BidirectionalIterator = requires( Iterator Position ) {
        {
            *Position
        };
        {
            ++Position
        } -> SameAs< Iterator& >;
        {
            --Position
        } -> SameAs< Iterator& >;
    };
}
