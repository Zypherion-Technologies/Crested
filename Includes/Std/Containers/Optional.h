#pragma once

#include "Crt/Security/Hardening.h"
#include "Std/Memory/Memory.h"

namespace Std
{
    struct NullOptionalType
    {
        constexpr explicit NullOptionalType(
            _In_ INT Tag
            ) noexcept
        {
            UNREFERENCED_PARAMETER( Tag );
        }
    };

    inline constexpr NullOptionalType NullOptional{ 0 };

    template< typename Type >
    class Optional
    {
    public:
        constexpr Optional(
            VOID
            ) noexcept :
            Empty(),
            Engaged( false )
        {
        }

        constexpr Optional(
            _In_ NullOptionalType Null
            ) noexcept :
            Empty(),
            Engaged( false )
        {
            UNREFERENCED_PARAMETER( Null );
        }

        Optional(
            _In_ const Type& Value
            ) :
            Engaged( false )
        {
            Emplace( Value );
        }

        Optional(
            _Inout_ Type&& Value
            ) :
            Engaged( false )
        {
            Emplace( Std::Move( Value ) );
        }

        template< typename... ArgumentTypes >
        explicit Optional(
            _In_ InPlaceTag Tag,
            _In_ ArgumentTypes&&... Arguments
            ) :
            Engaged( false )
        {
            UNREFERENCED_PARAMETER( Tag );

            Emplace( Std::Forward< ArgumentTypes >( Arguments )... );
        }

        Optional(
            _In_ const Optional& Other
            )
        requires IsCopyConstructible< Type >
            :
            Engaged( false )
        {
            if ( Other.Engaged )
            {
                Emplace( Other.Payload );
            }
        }

        Optional(
            _Inout_ Optional&& Other
            ) noexcept( IsNothrowMoveConstructible< Type > )
            requires IsMoveConstructible< Type >
            :
            Engaged( false )
        {
            if ( Other.Engaged )
            {
                Emplace( Std::Move( Other.Payload ) );
            }
        }

        ~Optional(
            VOID
            )
        {
            Reset();
        }

        Optional&
        operator=(
            _In_ NullOptionalType Null
            ) noexcept
        {
            UNREFERENCED_PARAMETER( Null );

            Reset();

            return *this;
        }

        Optional&
        operator=(
            _In_ const Optional& Other
            )
        requires IsCopyConstructible< Type > && IsCopyAssignable< Type >
        {
            if ( this == &Other )
            {
                return *this;
            }

            if ( Other.Engaged )
            {
                if ( Engaged )
                {
                    Payload = Other.Payload;
                }
                else
                {
                    Emplace( Other.Payload );
                }
            }
            else
            {
                Reset();
            }

            return *this;
        }

        Optional&
        operator=(
            _Inout_ Optional&& Other
            ) noexcept( IsNothrowMoveConstructible< Type > )
            requires IsMoveConstructible< Type > && IsMoveAssignable< Type >
        {
            if ( this == &Other )
            {
                return *this;
            }

            if ( Other.Engaged )
            {
                if ( Engaged )
                {
                    Payload = Std::Move( Other.Payload );
                }
                else
                {
                    Emplace( Std::Move( Other.Payload ) );
                }
            }
            else
            {
                Reset();
            }

            return *this;
        }

        template< typename... ArgumentTypes >
        Type&
        Emplace(
            _In_ ArgumentTypes&&... Arguments
            )
        {
            Reset();
            ConstructAt( AddressOf( Payload ), Std::Forward< ArgumentTypes >( Arguments )... );

            Engaged = true;

            return Payload;
        }

        VOID
        Reset(
            VOID
            ) noexcept
        {
            if ( Engaged )
            {
                DestroyAt( AddressOf( Payload ) );
                Engaged = false;
            }
        }

        [[nodiscard]]
        constexpr bool
        HasValue(
            VOID
            ) const noexcept
        {
            return Engaged;
        }

        [[nodiscard]]
        constexpr explicit
        operator bool(
            VOID
            ) const noexcept
        {
            return Engaged;
        }

        [[nodiscard]]
        Type&
        Value(
            VOID
            ) noexcept
        {
            if ( !CRT_CHECK_RANGE( Engaged ) )
            {
                return Crt::RangeSubstitute< Type >();
            }

            return Payload;
        }

        [[nodiscard]]
        const Type&
        Value(
            VOID
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( Engaged ) )
            {
                return Crt::RangeSubstitute< const Type >();
            }

            return Payload;
        }

        template< typename DefaultType >
        [[nodiscard]]
        Type
        ValueOr(
            _In_ DefaultType&& Default
            ) const
        {
            return Engaged ? Payload : static_cast< Type >( Std::Forward< DefaultType >( Default ) );
        }

        [[nodiscard]]
        Type&
        operator*(
            VOID
            ) noexcept
        {
            if ( !CRT_CHECK_RANGE( Engaged ) )
            {
                return Crt::RangeSubstitute< Type >();
            }

            return Payload;
        }

        [[nodiscard]]
        const Type&
        operator*(
            VOID
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( Engaged ) )
            {
                return Crt::RangeSubstitute< const Type >();
            }

            return Payload;
        }

        [[nodiscard]]
        Type*
        operator->(
            VOID
            ) noexcept
        {
            if ( !CRT_CHECK_RANGE( Engaged ) )
            {
                return &Crt::RangeSubstitute< Type >();
            }

            return AddressOf( Payload );
        }

        [[nodiscard]]
        const Type*
        operator->(
            VOID
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( Engaged ) )
            {
                return &Crt::RangeSubstitute< const Type >();
            }

            return AddressOf( Payload );
        }

    private:
        struct EmptyPayload
        {
        };

        union
        {
            EmptyPayload Empty;
            Type         Payload;
        };

        bool Engaged;
    };
}
