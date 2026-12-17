#pragma once

#include "Crt/Security/Hardening.h"
#include "Std/Core/Concepts.h"

namespace Std::Internal
{
    template< typename Pointer, typename Element >
    concept CompatibleDataPointer =
        IsPointer< Pointer > && IsConvertible< RemovePointer< Pointer > ( * )[], Element ( * )[] >;
}

namespace Std
{
    template< typename Type >
    class Span
    {
    public:
        constexpr Span(
            VOID
            ) noexcept :
            Elements( nullptr ),
            ElementCount( 0 )
        {
        }

        constexpr Span(
            _In_reads_opt_( Count ) Type* Pointer,
            _In_ SIZE_T Count
            ) noexcept :
            Elements( Pointer ),
            ElementCount( Count )
        {
        }

        constexpr Span(
            _In_ Type* FirstElement,
            _In_ Type* LastElement
            ) noexcept :
            Elements( FirstElement ),
            ElementCount( static_cast< SIZE_T >( LastElement - FirstElement ) )
        {
        }

        template< SIZE_T Count >
        constexpr Span(
            _In_ Type ( &Values )[ Count ]
            ) noexcept :
            Elements( Values ),
            ElementCount( Count )
        {
        }

        template< typename OtherType >
        requires IsConvertible< OtherType ( * )[], Type ( * )[] >
        constexpr Span(
            _In_ const Span< OtherType >& Other
            ) noexcept :
            Elements( Other.Data() ),
            ElementCount( Other.Size() )
        {
        }

        template< typename Container >
        requires requires( Container& Value ) {
            {
                Value.Data()
            } -> Internal::CompatibleDataPointer< Type >;
            {
                Value.Size()
            } -> ConvertibleTo< SIZE_T >;
        }

        constexpr Span(
            _In_ Container& Value
            ) noexcept :
            Elements( Value.Data() ),
            ElementCount( Value.Size() )
        {
        }

        [[nodiscard]]
        constexpr Type*
        Data(
            VOID
            ) const noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        constexpr SIZE_T
        Size(
            VOID
            ) const noexcept
        {
            return ElementCount;
        }

        [[nodiscard]]
        constexpr SIZE_T
        SizeInBytes(
            VOID
            ) const noexcept
        {
            return ElementCount * sizeof( Type );
        }

        [[nodiscard]]
        constexpr bool
        IsEmpty(
            VOID
            ) const noexcept
        {
            return ElementCount == 0;
        }

        [[nodiscard]]
        constexpr Type&
        operator[](
            _In_ SIZE_T Index
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( Index < ElementCount ) )
            {
                return Crt::RangeSubstitute< Type >();
            }

            return Elements[ Index ];
        }

        [[nodiscard]]
        constexpr Type&
        Front(
            VOID
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( ElementCount != 0 ) )
            {
                return Crt::RangeSubstitute< Type >();
            }

            return Elements[ 0 ];
        }

        [[nodiscard]]
        constexpr Type&
        Back(
            VOID
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( ElementCount != 0 ) )
            {
                return Crt::RangeSubstitute< Type >();
            }

            return Elements[ ElementCount - 1 ];
        }

        [[nodiscard]]
        constexpr Span
        First(
            _In_ SIZE_T Count
            ) const noexcept
        {
            return Span( Elements, Count < ElementCount ? Count : ElementCount );
        }

        [[nodiscard]]
        constexpr Span
        Last(
            _In_ SIZE_T Count
            ) const noexcept
        {
            const SIZE_T Clamped = Count < ElementCount ? Count : ElementCount;

            return Span( Elements + ( ElementCount - Clamped ), Clamped );
        }

        [[nodiscard]]
        constexpr Span
        Subspan(
            _In_ SIZE_T Offset,
            _In_ SIZE_T Count = static_cast< SIZE_T >( -1 )
            ) const noexcept
        {
            if ( Offset > ElementCount )
            {
                Offset = ElementCount;
            }

            const SIZE_T Available = ElementCount - Offset;

            return Span( Elements + Offset, Count < Available ? Count : Available );
        }

        [[nodiscard]]
        constexpr Type*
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
            ) const noexcept
        {
            return Elements + ElementCount;
        }

    private:
        Type*  Elements;
        SIZE_T ElementCount;
    };

    template< typename Type, SIZE_T Count >
    Span(
        Type ( & )[ Count ]
        ) -> Span< Type >;
}
