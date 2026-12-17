#pragma once

#include "Crt/Security/Hardening.h"
#include "Std/Algorithm/Modifying.h"
#include "Std/Containers/Span.h"
#include "Std/Core/InitializerList.h"
#include "Std/Memory/Allocator.h"
#include "Std/Memory/Memory.h"

namespace Std
{
    template< typename Type, typename AllocatorType = Allocator< Type > >
    class Vector
    {
    public:
        constexpr Vector(
            VOID
            ) noexcept :
            Elements( nullptr ),
            ElementCount( 0 ),
            ElementCapacity( 0 )
        {
        }

        Vector(
            _Inout_ Vector&& Other
            ) noexcept :
            Elements( Exchange( Other.Elements, nullptr ) ),
            ElementCount( Exchange( Other.ElementCount, 0 ) ),
            ElementCapacity( Exchange( Other.ElementCapacity, 0 ) )
        {
        }

        Vector(
            _In_ const Vector& Other
            ) = delete;

        ~Vector(
            VOID
            )
        {
            Release();
        }

        Vector&
        operator=(
            _Inout_ Vector&& Other
            ) noexcept
        {
            if ( this != &Other )
            {
                Type*        NewElements = Exchange( Other.Elements, nullptr );
                const SIZE_T NewCount    = Exchange( Other.ElementCount, 0 );
                const SIZE_T NewCapacity = Exchange( Other.ElementCapacity, 0 );

                Release();

                Elements        = NewElements;
                ElementCount    = NewCount;
                ElementCapacity = NewCapacity;
            }

            return *this;
        }

        Vector&
        operator=(
            _In_ const Vector& Other
            ) = delete;

        [[nodiscard]]
        bool
        Assign(
            _In_reads_( Count ) const Type* Source,
            _In_ SIZE_T Count
            )
        {
            Vector Replacement;

            if ( !Replacement.Reserve( Count ) )
            {
                return false;
            }

            UninitializedCopy( Source, Count, Replacement.Elements );

            Replacement.ElementCount = Count;

            *this = Std::Move( Replacement );

            return true;
        }

        [[nodiscard]]
        bool
        Assign(
            _In_ InitializerList< Type > Values
            )
        {
            return Assign( Values.begin(), Values.size() );
        }

        [[nodiscard]]
        bool
        CopyFrom(
            _In_ const Vector& Other
            )
        {
            return this == &Other || Assign( Other.Elements, Other.ElementCount );
        }

        [[nodiscard]]
        bool
        Reserve(
            _In_ SIZE_T Capacity
            )
        {
            if ( Capacity <= ElementCapacity )
            {
                return true;
            }

            if ( Capacity > MaximumSize )
            {
                return false;
            }

            return Reallocate( Capacity );
        }

        [[nodiscard]]
        bool
        ShrinkToFit(
            VOID
            )
        {
            if ( ElementCount == ElementCapacity )
            {
                return true;
            }

            if ( ElementCount == 0 )
            {
                Release();
                return true;
            }

            return Reallocate( ElementCount );
        }

        [[nodiscard]]
        bool
        Resize(
            _In_ SIZE_T Count
            )
        {
            if ( Count > ElementCount )
            {
                if ( !Reserve( Count ) )
                {
                    return false;
                }

                UninitializedValueConstruct( Elements + ElementCount, Count - ElementCount );
            }
            else
            {
                Destroy( Elements + Count, ElementCount - Count );
            }

            ElementCount = Count;

            return true;
        }

        [[nodiscard]]
        bool
        Resize(
            _In_ SIZE_T Count,
            _In_ const Type& Value
            )
        {
            if ( Count > ElementCount )
            {
                if ( Count > ElementCapacity )
                {
                    Vector Replacement;

                    if ( !Replacement.Reserve( Count ) )
                    {
                        return false;
                    }

                    UninitializedFill( Replacement.Elements + ElementCount, Count - ElementCount, Value );
                    UninitializedRelocate( Elements, ElementCount, Replacement.Elements );

                    Replacement.ElementCount = Count;
                    ElementCount             = 0;

                    *this = Std::Move( Replacement );

                    return true;
                }

                UninitializedFill( Elements + ElementCount, Count - ElementCount, Value );
            }
            else
            {
                Destroy( Elements + Count, ElementCount - Count );
            }

            ElementCount = Count;

            return true;
        }

        template< typename... ArgumentTypes >
        [[nodiscard]]
        bool
        EmplaceBack(
            _In_ ArgumentTypes&&... Arguments
            )
        {
            if ( ElementCount < ElementCapacity )
            {
                ConstructAt( Elements + ElementCount, Std::Forward< ArgumentTypes >( Arguments )... );
                ElementCount++;

                return true;
            }

            const SIZE_T NewCapacity = GrowthCapacity( ElementCount + 1 );
            Type*        Replacement = NewCapacity != 0 ? AllocatorType::Allocate( NewCapacity ) : nullptr;

            if ( Replacement == nullptr )
            {
                return false;
            }

            ConstructAt( Replacement + ElementCount, Std::Forward< ArgumentTypes >( Arguments )... );
            UninitializedRelocate( Elements, ElementCount, Replacement );

            AllocatorType::Deallocate( Elements, ElementCapacity );

            Elements        = Replacement;
            ElementCapacity = NewCapacity;
            ElementCount++;

            return true;
        }

        [[nodiscard]]
        bool
        PushBack(
            _In_ const Type& Value
            )
        {
            return EmplaceBack( Value );
        }

        [[nodiscard]]
        bool
        PushBack(
            _Inout_ Type&& Value
            )
        {
            return EmplaceBack( Std::Move( Value ) );
        }

        template< typename... ArgumentTypes >
        [[nodiscard]]
        bool
        Emplace(
            _In_ SIZE_T Index,
            _In_ ArgumentTypes&&... Arguments
            )
        {
            if ( Index >= ElementCount )
            {
                return EmplaceBack( Std::Forward< ArgumentTypes >( Arguments )... );
            }

            if ( ElementCount == ElementCapacity )
            {
                const SIZE_T NewCapacity = GrowthCapacity( ElementCount + 1 );
                Type*        Replacement = AllocatorType::Allocate( NewCapacity );

                if ( Replacement == nullptr )
                {
                    return false;
                }

                ConstructAt( Replacement + Index, Std::Forward< ArgumentTypes >( Arguments )... );
                UninitializedRelocate( Elements, Index, Replacement );
                UninitializedRelocate( Elements + Index, ElementCount - Index, Replacement + Index + 1 );

                AllocatorType::Deallocate( Elements, ElementCapacity );

                Elements        = Replacement;
                ElementCapacity = NewCapacity;
                ElementCount++;

                return true;
            }

            Type Value( Std::Forward< ArgumentTypes >( Arguments )... );

            ConstructAt( Elements + ElementCount, Std::Move( Elements[ ElementCount - 1 ] ) );
            MoveBackward( Elements + Index, Elements + ElementCount - 1, Elements + ElementCount );

            Elements[ Index ] = Std::Move( Value );
            ElementCount++;

            return true;
        }

        [[nodiscard]]
        bool
        Insert(
            _In_ SIZE_T Index,
            _In_ const Type& Value
            )
        {
            return Emplace( Index, Value );
        }

        [[nodiscard]]
        bool
        Insert(
            _In_ SIZE_T Index,
            _Inout_ Type&& Value
            )
        {
            return Emplace( Index, Std::Move( Value ) );
        }

        VOID
        PopBack(
            VOID
            ) noexcept
        {
            if ( ElementCount != 0 )
            {
                ElementCount--;
                DestroyAt( Elements + ElementCount );
            }
        }

        VOID
        Erase(
            _In_ SIZE_T Index,
            _In_ SIZE_T Count = 1
            )
        {
            if ( Index >= ElementCount || Count == 0 )
            {
                return;
            }

            const SIZE_T Available = ElementCount - Index;
            const SIZE_T Removed   = Count < Available ? Count : Available;

            Std::Move( Elements + Index + Removed, Elements + ElementCount, Elements + Index );
            Destroy( Elements + ElementCount - Removed, Removed );

            ElementCount -= Removed;
        }

        VOID
        Clear(
            VOID
            ) noexcept
        {
            Destroy( Elements, ElementCount );

            ElementCount = 0;
        }

        [[nodiscard]]
        Type&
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
        const Type&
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
        Type&
        Front(
            VOID
            ) noexcept
        {
            if ( !CRT_CHECK_RANGE( ElementCount != 0 ) )
            {
                return Crt::RangeSubstitute< Type >();
            }

            return Elements[ 0 ];
        }

        [[nodiscard]]
        const Type&
        Front(
            VOID
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( ElementCount != 0 ) )
            {
                return Crt::RangeSubstitute< const Type >();
            }

            return Elements[ 0 ];
        }

        [[nodiscard]]
        Type&
        Back(
            VOID
            ) noexcept
        {
            if ( !CRT_CHECK_RANGE( ElementCount != 0 ) )
            {
                return Crt::RangeSubstitute< Type >();
            }

            return Elements[ ElementCount - 1 ];
        }

        [[nodiscard]]
        const Type&
        Back(
            VOID
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( ElementCount != 0 ) )
            {
                return Crt::RangeSubstitute< const Type >();
            }

            return Elements[ ElementCount - 1 ];
        }

        [[nodiscard]]
        Type*
        Data(
            VOID
            ) noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        const Type*
        Data(
            VOID
            ) const noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        SIZE_T
        Size(
            VOID
            ) const noexcept
        {
            return ElementCount;
        }

        [[nodiscard]]
        SIZE_T
        Capacity(
            VOID
            ) const noexcept
        {
            return ElementCapacity;
        }

        [[nodiscard]]
        bool
        IsEmpty(
            VOID
            ) const noexcept
        {
            return ElementCount == 0;
        }

        [[nodiscard]]
        Span< Type >
        AsSpan(
            VOID
            ) noexcept
        {
            return Span< Type >( Elements, ElementCount );
        }

        [[nodiscard]]
        Span< const Type >
        AsSpan(
            VOID
            ) const noexcept
        {
            return Span< const Type >( Elements, ElementCount );
        }

        [[nodiscard]]
        Type*
        begin(
            VOID
            ) noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        const Type*
        begin(
            VOID
            ) const noexcept
        {
            return Elements;
        }

        [[nodiscard]]
        Type*
        end(
            VOID
            ) noexcept
        {
            return Elements + ElementCount;
        }

        [[nodiscard]]
        const Type*
        end(
            VOID
            ) const noexcept
        {
            return Elements + ElementCount;
        }

        [[nodiscard]]
        friend bool
        operator==(
            _In_ const Vector& Left,
            _In_ const Vector& Right
            )
        {
            return Equal( Left.begin(), Left.end(), Right.begin(), Right.end() );
        }

    private:
        static constexpr SIZE_T MaximumSize     = AllocatorType::MaximumCount;
        static constexpr SIZE_T MinimumCapacity = 4;

        [[nodiscard]]
        SIZE_T
        GrowthCapacity(
            _In_ SIZE_T Required
            ) const noexcept
        {
            SIZE_T Capacity = ElementCapacity < MaximumSize / 2 ? ElementCapacity * 2 : MaximumSize;

            if ( Capacity < MinimumCapacity )
            {
                Capacity = MinimumCapacity;
            }

            return Capacity > Required ? Capacity : Required;
        }

        [[nodiscard]]
        bool
        Reallocate(
            _In_ SIZE_T NewCapacity
            )
        {
            Type* Replacement = AllocatorType::Allocate( NewCapacity );

            if ( Replacement == nullptr )
            {
                return false;
            }

            UninitializedRelocate( Elements, ElementCount, Replacement );

            AllocatorType::Deallocate( Elements, ElementCapacity );

            Elements        = Replacement;
            ElementCapacity = NewCapacity;

            return true;
        }

        VOID
        Release(
            VOID
            ) noexcept
        {
            Destroy( Elements, ElementCount );

            if ( Elements != nullptr )
            {
                AllocatorType::Deallocate( Elements, ElementCapacity );
            }

            Elements        = nullptr;
            ElementCount    = 0;
            ElementCapacity = 0;
        }

        Type*  Elements;
        SIZE_T ElementCount;
        SIZE_T ElementCapacity;
    };
}
