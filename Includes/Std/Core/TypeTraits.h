#pragma once

#include "Crt/Core/Platform.h"

namespace Std
{
    template< typename ValueType, ValueType ConstantValue >
    struct IntegralConstant
    {
        static constexpr ValueType Value = ConstantValue;
    };

    using TrueType  = IntegralConstant< bool, true >;
    using FalseType = IntegralConstant< bool, false >;

    template< typename Type >
    struct TypeIdentity
    {
        using Result = Type;
    };

    template< typename Left, typename Right >
    inline constexpr bool IsSame = false;

    template< typename Type >
    inline constexpr bool IsSame< Type, Type > = true;

    template< typename Type, typename... Candidates >
    inline constexpr bool IsAnyOf = ( IsSame< Type, Candidates > || ... );

    template< typename Type >
    inline constexpr bool IsConst = false;

    template< typename Type >
    inline constexpr bool IsConst< const Type > = true;

    template< typename Type >
    inline constexpr bool IsVolatile = false;

    template< typename Type >
    inline constexpr bool IsVolatile< volatile Type > = true;

    template< typename Type >
    inline constexpr bool IsLvalueReference = false;

    template< typename Type >
    inline constexpr bool IsLvalueReference< Type& > = true;

    template< typename Type >
    inline constexpr bool IsRvalueReference = false;

    template< typename Type >
    inline constexpr bool IsRvalueReference< Type&& > = true;

    template< typename Type >
    inline constexpr bool IsReference = IsLvalueReference< Type > || IsRvalueReference< Type >;

    template< typename Type >
    inline constexpr bool IsArray = false;

    template< typename Type >
    inline constexpr bool IsArray< Type[] > = true;

    template< typename Type, SIZE_T Count >
    inline constexpr bool IsArray< Type[ Count ] > = true;

    template< typename Type >
    inline constexpr bool IsFunction = !IsConst< const Type > && !IsReference< Type >;
}

namespace Std::Internal
{
    template< typename Type >
    struct RemoveConstTrait
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemoveConstTrait< const Type >
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemoveVolatileTrait
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemoveVolatileTrait< volatile Type >
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemoveReferenceTrait
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemoveReferenceTrait< Type& >
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemoveReferenceTrait< Type&& >
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemovePointerTrait
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemovePointerTrait< Type* >
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemovePointerTrait< Type* const >
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemovePointerTrait< Type* volatile >
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemovePointerTrait< Type* const volatile >
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemoveExtentTrait
    {
        using Result = Type;
    };

    template< typename Type >
    struct RemoveExtentTrait< Type[] >
    {
        using Result = Type;
    };

    template< typename Type, SIZE_T Count >
    struct RemoveExtentTrait< Type[ Count ] >
    {
        using Result = Type;
    };

    template< bool Condition, typename WhenTrue, typename WhenFalse >
    struct ConditionalTrait
    {
        using Result = WhenTrue;
    };

    template< typename WhenTrue, typename WhenFalse >
    struct ConditionalTrait< false, WhenTrue, WhenFalse >
    {
        using Result = WhenFalse;
    };

    template< bool Condition, typename Type >
    struct EnableIfTrait
    {
    };

    template< typename Type >
    struct EnableIfTrait< true, Type >
    {
        using Result = Type;
    };

    template< typename Type >
    auto
    AddLvalueReferenceHelper(
        _In_ INT Preferred
        ) -> TypeIdentity< Type& >;

    template< typename Type >
    auto
    AddLvalueReferenceHelper(
        _In_ LONG Fallback
        ) -> TypeIdentity< Type >;

    template< typename Type >
    auto
    AddRvalueReferenceHelper(
        _In_ INT Preferred
        ) -> TypeIdentity< Type&& >;

    template< typename Type >
    auto
    AddRvalueReferenceHelper(
        _In_ LONG Fallback
        ) -> TypeIdentity< Type >;

    template< typename Type >
    struct UnderlyingTypeTrait
    {
        using Result = __underlying_type( Type );
    };

    template< typename Type >
    struct MakeUnsignedTrait;

    template<>
    struct MakeUnsignedTrait< char >
    {
        using Result = unsigned char;
    };

    template<>
    struct MakeUnsignedTrait< signed char >
    {
        using Result = unsigned char;
    };

    template<>
    struct MakeUnsignedTrait< unsigned char >
    {
        using Result = unsigned char;
    };

    template<>
    struct MakeUnsignedTrait< wchar_t >
    {
        using Result = unsigned short;
    };

    template<>
    struct MakeUnsignedTrait< char8_t >
    {
        using Result = unsigned char;
    };

    template<>
    struct MakeUnsignedTrait< char16_t >
    {
        using Result = unsigned short;
    };

    template<>
    struct MakeUnsignedTrait< char32_t >
    {
        using Result = unsigned int;
    };

    template<>
    struct MakeUnsignedTrait< short >
    {
        using Result = unsigned short;
    };

    template<>
    struct MakeUnsignedTrait< unsigned short >
    {
        using Result = unsigned short;
    };

    template<>
    struct MakeUnsignedTrait< int >
    {
        using Result = unsigned int;
    };

    template<>
    struct MakeUnsignedTrait< unsigned int >
    {
        using Result = unsigned int;
    };

    template<>
    struct MakeUnsignedTrait< long >
    {
        using Result = unsigned long;
    };

    template<>
    struct MakeUnsignedTrait< unsigned long >
    {
        using Result = unsigned long;
    };

    template<>
    struct MakeUnsignedTrait< long long >
    {
        using Result = unsigned long long;
    };

    template<>
    struct MakeUnsignedTrait< unsigned long long >
    {
        using Result = unsigned long long;
    };

    template< typename Type >
    struct MakeSignedTrait
    {
        using Result = Type;
    };

    template<>
    struct MakeSignedTrait< unsigned char >
    {
        using Result = signed char;
    };

    template<>
    struct MakeSignedTrait< char >
    {
        using Result = signed char;
    };

    template<>
    struct MakeSignedTrait< unsigned short >
    {
        using Result = short;
    };

    template<>
    struct MakeSignedTrait< unsigned int >
    {
        using Result = int;
    };

    template<>
    struct MakeSignedTrait< unsigned long >
    {
        using Result = long;
    };

    template<>
    struct MakeSignedTrait< unsigned long long >
    {
        using Result = long long;
    };
}

namespace Std
{
    template< typename Type >
    using RemoveConst = typename Internal::RemoveConstTrait< Type >::Result;

    template< typename Type >
    using RemoveVolatile = typename Internal::RemoveVolatileTrait< Type >::Result;

    template< typename Type >
    using RemoveConstVolatile = RemoveConst< RemoveVolatile< Type > >;

    template< typename Type >
    using RemoveReference = typename Internal::RemoveReferenceTrait< Type >::Result;

    template< typename Type >
    using RemoveConstVolatileReference = RemoveConstVolatile< RemoveReference< Type > >;

    template< typename Type >
    using RemovePointer = typename Internal::RemovePointerTrait< Type >::Result;

    template< typename Type >
    using RemoveExtent = typename Internal::RemoveExtentTrait< Type >::Result;

    template< bool Condition, typename WhenTrue, typename WhenFalse >
    using Conditional = typename Internal::ConditionalTrait< Condition, WhenTrue, WhenFalse >::Result;

    template< bool Condition, typename Type = VOID >
    using EnableIf = typename Internal::EnableIfTrait< Condition, Type >::Result;

    template< typename Type >
    using AddConst = const Type;

    template< typename Type >
    using AddPointer = RemoveReference< Type >*;

    template< typename Type >
    using AddLvalueReference = typename decltype( Internal::AddLvalueReferenceHelper< Type >( 0 ) )::Result;

    template< typename Type >
    using AddRvalueReference = typename decltype( Internal::AddRvalueReferenceHelper< Type >( 0 ) )::Result;

    template< typename Type >
    using MakeUnsigned = typename Internal::MakeUnsignedTrait< RemoveConstVolatile< Type > >::Result;

    template< typename Type >
    using MakeSigned = typename Internal::MakeSignedTrait< RemoveConstVolatile< Type > >::Result;

    template< typename Type >
    using UnderlyingType = typename Internal::UnderlyingTypeTrait< Type >::Result;

    template< typename Type >
    using Decay = Conditional<
        IsArray< RemoveReference< Type > >,
        RemoveExtent< RemoveReference< Type > >*,
        Conditional<
            IsFunction< RemoveReference< Type > >,
            AddPointer< Type >,
            RemoveConstVolatileReference< Type > > >;

    template< typename Type >
    AddRvalueReference< Type >
    DeclareValue(
        VOID
        ) noexcept;

    template< typename Type >
    inline constexpr bool IsVoid = IsSame< RemoveConstVolatile< Type >, VOID >;

    template< typename Type >
    inline constexpr bool IsNullPointer = IsSame< RemoveConstVolatile< Type >, decltype( nullptr ) >;

    template< typename Type >
    inline constexpr bool IsIntegral = IsAnyOf<
        RemoveConstVolatile< Type >,
        bool,
        char,
        signed char,
        unsigned char,
        wchar_t,
        char8_t,
        char16_t,
        char32_t,
        short,
        unsigned short,
        int,
        unsigned int,
        long,
        unsigned long,
        long long,
        unsigned long long >;

    template< typename Type >
    inline constexpr bool IsFloatingPoint = IsAnyOf< RemoveConstVolatile< Type >, float, double, long double >;

    template< typename Type >
    inline constexpr bool IsArithmetic = IsIntegral< Type > || IsFloatingPoint< Type >;

    template< typename Type >
    inline constexpr bool IsPointer = false;

    template< typename Type >
    inline constexpr bool IsPointer< Type* > = true;

    template< typename Type >
    inline constexpr bool IsPointer< Type* const > = true;

    template< typename Type >
    inline constexpr bool IsPointer< Type* volatile > = true;

    template< typename Type >
    inline constexpr bool IsPointer< Type* const volatile > = true;

    template< typename Type >
    inline constexpr bool IsEnum = __is_enum( Type );

    template< typename Type >
    inline constexpr bool IsClass = __is_class( Type );

    template< typename Type >
    inline constexpr bool IsUnion = __is_union( Type );

    template< typename Type >
    inline constexpr bool IsEmpty = __is_empty( Type );

    template< typename Type >
    inline constexpr bool IsPolymorphic = __is_polymorphic( Type );

    template< typename Type >
    inline constexpr bool IsAbstract = __is_abstract( Type );

    template< typename Type >
    inline constexpr bool IsFinal = __is_final( Type );

    template< typename Type >
    inline constexpr bool IsStandardLayout = __is_standard_layout( Type );

    template< typename Type >
    inline constexpr bool IsScalar =
        IsArithmetic< Type > || IsEnum< Type > || IsPointer< Type > || IsNullPointer< Type >;

    template< typename Type >
    inline constexpr bool IsTriviallyCopyable = __is_trivially_copyable( Type );

    template< typename Type >
    inline constexpr bool IsTriviallyDestructible = __is_trivially_destructible( Type );

    template< typename Type >
    inline constexpr bool IsTriviallyDefaultConstructible = __is_trivially_constructible( Type );

    template< typename Type, typename... ArgumentTypes >
    inline constexpr bool IsConstructible = __is_constructible( Type, ArgumentTypes... );

    template< typename Type, typename... ArgumentTypes >
    inline constexpr bool IsNothrowConstructible = __is_nothrow_constructible( Type, ArgumentTypes... );

    template< typename Type >
    inline constexpr bool IsDefaultConstructible = IsConstructible< Type >;

    template< typename Type >
    inline constexpr bool IsCopyConstructible = IsConstructible< Type, AddLvalueReference< const Type > >;

    template< typename Type >
    inline constexpr bool IsMoveConstructible = IsConstructible< Type, AddRvalueReference< Type > >;

    template< typename Type >
    inline constexpr bool IsNothrowMoveConstructible = IsNothrowConstructible< Type, AddRvalueReference< Type > >;

    template< typename Target, typename Source >
    inline constexpr bool IsAssignable = __is_assignable( Target, Source );

    template< typename Type >
    inline constexpr bool IsCopyAssignable =
        IsAssignable< AddLvalueReference< Type >, AddLvalueReference< const Type > >;

    template< typename Type >
    inline constexpr bool IsMoveAssignable = IsAssignable< AddLvalueReference< Type >, AddRvalueReference< Type > >;

    template< typename Base, typename Derived >
    inline constexpr bool IsBaseOf = __is_base_of( Base, Derived );

#if defined( CRT_COMPILER_MSVC )
    template< typename Source, typename Target >
    inline constexpr bool IsConvertible = __is_convertible_to( Source, Target );
#else
    template< typename Source, typename Target >
    inline constexpr bool IsConvertible = __is_convertible( Source, Target );
#endif

    template< typename Type >
    inline constexpr bool IsSigned = false;

    template< typename Type >
    requires IsArithmetic< Type >
    inline constexpr bool IsSigned< Type > =
        static_cast< RemoveConstVolatile< Type > >( -1 ) < static_cast< RemoveConstVolatile< Type > >( 0 );

    template< typename Type >
    inline constexpr bool IsUnsigned = IsArithmetic< Type > && !IsSigned< Type >;

    [[nodiscard]]
    constexpr bool
    IsConstantEvaluated(
        VOID
        ) noexcept
    {
        return __builtin_is_constant_evaluated();
    }
}
