#pragma once

#include "Crt/Memory/New.h"
#include "Std/Core/Utility.h"

namespace Std
{
    template< typename Type >
    struct DefaultDelete
    {
        VOID
        operator()(
            _In_opt_ Type* Pointer
            ) const noexcept
        {
            static_assert( sizeof( Type ) > 0, "Cannot delete an incomplete type." );

            delete Pointer;
        }
    };

    template< typename Type >
    struct DefaultDelete< Type[] >
    {
        VOID
        operator()(
            _In_opt_ Type* Pointer
            ) const noexcept
        {
            static_assert( sizeof( Type ) > 0, "Cannot delete an incomplete type." );

            delete[] Pointer;
        }
    };

    template< typename Type, typename DeleterType = DefaultDelete< Type > >
    class UniquePointer
    {
    public:
        constexpr UniquePointer(
            VOID
            ) noexcept :
            Pointer( nullptr )
        {
        }

        constexpr UniquePointer(
            _In_ decltype( nullptr )
            ) noexcept :
            Pointer( nullptr )
        {
        }

        explicit UniquePointer(
            _In_opt_ Type* Owned
            ) noexcept :
            Pointer( Owned )
        {
        }

        UniquePointer(
            _Inout_ UniquePointer&& Other
            ) noexcept :
            Pointer( Other.Release() )
        {
        }

        template< typename OtherType >
        requires IsConvertible< OtherType*, Type* >
        UniquePointer(
            _Inout_ UniquePointer< OtherType >&& Other
            ) noexcept :
            Pointer( Other.Release() )
        {
        }

        UniquePointer(
            _In_ const UniquePointer& Other
            ) = delete;

        ~UniquePointer(
            VOID
            )
        {
            Reset();
        }

        UniquePointer&
        operator=(
            _Inout_ UniquePointer&& Other
            ) noexcept
        {
            if ( this != &Other )
            {
                Reset( Other.Release() );
            }

            return *this;
        }

        UniquePointer&
        operator=(
            _In_ decltype( nullptr )
            ) noexcept
        {
            Reset();

            return *this;
        }

        UniquePointer&
        operator=(
            _In_ const UniquePointer& Other
            ) = delete;

        [[nodiscard]]
        Type*
        Get(
            VOID
            ) const noexcept
        {
            return Pointer;
        }

        [[nodiscard]]
        Type*
        Release(
            VOID
            ) noexcept
        {
            return Exchange( Pointer, nullptr );
        }

        VOID
        Reset(
            _In_opt_ Type* Owned = nullptr
            ) noexcept
        {
            if ( Owned != nullptr && Owned == Pointer )
            {
                return;
            }

            Type* Previous = Exchange( Pointer, Owned );

            if ( Previous != nullptr )
            {
                DeleterType{}( Previous );
            }
        }

        [[nodiscard]]
        Type&
        operator*(
            VOID
            ) const noexcept
        {
            return *Pointer;
        }

        [[nodiscard]]
        Type*
        operator->(
            VOID
            ) const noexcept
        {
            return Pointer;
        }

        [[nodiscard]]
        explicit
        operator bool(
            VOID
            ) const noexcept
        {
            return Pointer != nullptr;
        }

    private:
        Type* Pointer;
    };

    template< typename Type, typename DeleterType >
    class UniquePointer< Type[], DeleterType >
    {
    public:
        constexpr UniquePointer(
            VOID
            ) noexcept :
            Pointer( nullptr )
        {
        }

        explicit UniquePointer(
            _In_opt_ Type* Owned
            ) noexcept :
            Pointer( Owned )
        {
        }

        UniquePointer(
            _Inout_ UniquePointer&& Other
            ) noexcept :
            Pointer( Other.Release() )
        {
        }

        UniquePointer(
            _In_ const UniquePointer& Other
            ) = delete;

        ~UniquePointer(
            VOID
            )
        {
            Reset();
        }

        UniquePointer&
        operator=(
            _Inout_ UniquePointer&& Other
            ) noexcept
        {
            if ( this != &Other )
            {
                Reset( Other.Release() );
            }

            return *this;
        }

        UniquePointer&
        operator=(
            _In_ const UniquePointer& Other
            ) = delete;

        [[nodiscard]]
        Type*
        Get(
            VOID
            ) const noexcept
        {
            return Pointer;
        }

        [[nodiscard]]
        Type*
        Release(
            VOID
            ) noexcept
        {
            return Exchange( Pointer, nullptr );
        }

        VOID
        Reset(
            _In_opt_ Type* Owned = nullptr
            ) noexcept
        {
            if ( Owned != nullptr && Owned == Pointer )
            {
                return;
            }

            Type* Previous = Exchange( Pointer, Owned );

            if ( Previous != nullptr )
            {
                DeleterType{}( Previous );
            }
        }

        [[nodiscard]]
        Type&
        operator[](
            _In_ SIZE_T Index
            ) const noexcept
        {
            return Pointer[ Index ];
        }

        [[nodiscard]]
        explicit
        operator bool(
            VOID
            ) const noexcept
        {
            return Pointer != nullptr;
        }

    private:
        Type* Pointer;
    };

    template< typename Type, typename... ArgumentTypes >
    requires( !IsArray< Type > )
    [[nodiscard]]
    UniquePointer< Type >
    MakeUnique(
        _In_ ArgumentTypes&&... Arguments
        )
    {
        return UniquePointer< Type >( new ( std::nothrow ) Type( Std::Forward< ArgumentTypes >( Arguments )... ) );
    }

    template< typename Type >
    requires( IsArray< Type > )
    [[nodiscard]]
    UniquePointer< Type >
    MakeUnique(
        _In_ SIZE_T Count
        )
    {
        using ElementType = RemoveExtent< Type >;

        return UniquePointer< Type >( new ( std::nothrow ) ElementType[ Count ]() );
    }
}
