#pragma once

#include "Std/Core/TypeTraits.h"

namespace Std
{
    enum class MemoryOrder : INT
    {
        Relaxed,
        Acquire,
        Release,
        AcquireRelease,
        SequentiallyConsistent
    };
}

namespace Std::Internal
{
    template< SIZE_T Size >
    struct AtomicIntegerTrait;

    template<>
    struct AtomicIntegerTrait< 1 >
    {
        using Result = CHAR;
    };

    template<>
    struct AtomicIntegerTrait< 2 >
    {
        using Result = SHORT;
    };

    template<>
    struct AtomicIntegerTrait< 4 >
    {
        using Result = LONG;
    };

    template<>
    struct AtomicIntegerTrait< 8 >
    {
        using Result = LONG64;
    };

    template< typename Type >
    using AtomicInteger = typename AtomicIntegerTrait< sizeof( Type ) >::Result;

    template< typename Type >
    inline constexpr bool IsAtomicCandidate =
        ( IsIntegral< Type > || IsPointer< Type > || IsEnum< Type > ) &&
        ( sizeof( Type ) == 1 || sizeof( Type ) == 2 || sizeof( Type ) == 4 || sizeof( Type ) == 8 );

    template< typename Type >
    inline constexpr bool IsAtomicArithmetic =
        ( IsIntegral< Type > && !IsSame< RemoveConstVolatile< Type >, bool > ) || IsPointer< Type >;

    template< typename Type >
    inline constexpr bool IsAtomicBitwise = IsIntegral< Type > && !IsSame< RemoveConstVolatile< Type >, bool >;

#if !defined( CRT_COMPILER_MSVC )
    [[nodiscard]]
    constexpr INT
    ToGnuOrder(
        _In_ MemoryOrder Order
        ) noexcept
    {
        switch ( Order )
        {
            case MemoryOrder::Relaxed:
                return __ATOMIC_RELAXED;

            case MemoryOrder::Acquire:
                return __ATOMIC_ACQUIRE;

            case MemoryOrder::Release:
                return __ATOMIC_RELEASE;

            case MemoryOrder::AcquireRelease:
                return __ATOMIC_ACQ_REL;

            default:
                return __ATOMIC_SEQ_CST;
        }
    }

    [[nodiscard]]
    constexpr INT
    ToGnuLoadOrder(
        _In_ MemoryOrder Order
        ) noexcept
    {
        return Order == MemoryOrder::Relaxed || Order == MemoryOrder::Acquire ? ToGnuOrder( Order ) : __ATOMIC_SEQ_CST;
    }

    [[nodiscard]]
    constexpr INT
    ToGnuStoreOrder(
        _In_ MemoryOrder Order
        ) noexcept
    {
        return Order == MemoryOrder::Relaxed || Order == MemoryOrder::Release ? ToGnuOrder( Order ) : __ATOMIC_SEQ_CST;
    }

    [[nodiscard]]
    constexpr INT
    ToGnuFailureOrder(
        _In_ MemoryOrder Order
        ) noexcept
    {
        if ( Order == MemoryOrder::Release || Order == MemoryOrder::Relaxed )
        {
            return __ATOMIC_RELAXED;
        }

        return Order == MemoryOrder::AcquireRelease || Order == MemoryOrder::Acquire ? __ATOMIC_ACQUIRE
                                                                                     : __ATOMIC_SEQ_CST;
    }
#endif
}

namespace Std
{
    template< typename Type >
    requires( Internal::IsAtomicCandidate< Type > )
    class Atomic
    {
    public:
        using DifferenceType = Conditional< IsPointer< Type >, SSIZE_T, Type >;

        constexpr Atomic(
            VOID
            ) noexcept :
            Value()
        {
        }

        constexpr Atomic(
            _In_ Type Initial
            ) noexcept :
            Value( Initial )
        {
        }

        Atomic(
            _In_ const Atomic& Other
            ) = delete;

        Atomic&
        operator=(
            _In_ const Atomic& Other
            ) = delete;

        [[nodiscard]]
        Type
        Load(
            _In_ MemoryOrder Order = MemoryOrder::SequentiallyConsistent
            ) const noexcept
        {
#if defined( CRT_COMPILER_MSVC )
            UNREFERENCED_PARAMETER( Order );

#if defined( CRT_ARCH_X86 )
            if constexpr ( sizeof( Type ) == 8 )
            {
                return __builtin_bit_cast( Type, _InterlockedCompareExchange64( Target(), 0, 0 ) );
            }
            else
#endif
            {
                const IntegerType Raw = *Target();

                _ReadWriteBarrier();

                return __builtin_bit_cast( Type, Raw );
            }
#else
            Type Result;

            __atomic_load( &Value, &Result, Internal::ToGnuLoadOrder( Order ) );

            return Result;
#endif
        }

        VOID
        Store(
            _In_ Type Desired,
            _In_ MemoryOrder Order = MemoryOrder::SequentiallyConsistent
            ) noexcept
        {
#if defined( CRT_COMPILER_MSVC )
#if defined( CRT_ARCH_X86 )
            constexpr bool NeedsInterlockedStore = sizeof( Type ) == 8;
#else
            constexpr bool NeedsInterlockedStore = false;
#endif

            if ( Order == MemoryOrder::SequentiallyConsistent || NeedsInterlockedStore )
            {
                Exchange( Desired, Order );
                return;
            }

            _ReadWriteBarrier();

            *Target() = __builtin_bit_cast( IntegerType, Desired );
#else
            __atomic_store( &Value, &Desired, Internal::ToGnuStoreOrder( Order ) );
#endif
        }

        Type
        Exchange(
            _In_ Type Desired,
            _In_ MemoryOrder Order = MemoryOrder::SequentiallyConsistent
            ) noexcept
        {
#if defined( CRT_COMPILER_MSVC )
            UNREFERENCED_PARAMETER( Order );

            const IntegerType Operand = __builtin_bit_cast( IntegerType, Desired );
            IntegerType       Previous;

            if constexpr ( sizeof( Type ) == 1 )
            {
                Previous = _InterlockedExchange8( Target(), Operand );
            }
            else if constexpr ( sizeof( Type ) == 2 )
            {
                Previous = _InterlockedExchange16( Target(), Operand );
            }
            else if constexpr ( sizeof( Type ) == 4 )
            {
                Previous = _InterlockedExchange( Target(), Operand );
            }
            else
            {
#if defined( CRT_ARCH_X86 )
                Previous = InterlockedExchange64( Target(), Operand );
#else
                Previous = _InterlockedExchange64( Target(), Operand );
#endif
            }

            return __builtin_bit_cast( Type, Previous );
#else
            Type Result;

            __atomic_exchange( &Value, &Desired, &Result, Internal::ToGnuOrder( Order ) );

            return Result;
#endif
        }

        bool
        CompareExchange(
            _Inout_ Type& Expected,
            _In_ Type Desired,
            _In_ MemoryOrder Order = MemoryOrder::SequentiallyConsistent
            ) noexcept
        {
#if defined( CRT_COMPILER_MSVC )
            UNREFERENCED_PARAMETER( Order );

            const IntegerType Comparand   = __builtin_bit_cast( IntegerType, Expected );
            const IntegerType Replacement = __builtin_bit_cast( IntegerType, Desired );
            IntegerType       Previous;

            if constexpr ( sizeof( Type ) == 1 )
            {
                Previous = _InterlockedCompareExchange8( Target(), Replacement, Comparand );
            }
            else if constexpr ( sizeof( Type ) == 2 )
            {
                Previous = _InterlockedCompareExchange16( Target(), Replacement, Comparand );
            }
            else if constexpr ( sizeof( Type ) == 4 )
            {
                Previous = _InterlockedCompareExchange( Target(), Replacement, Comparand );
            }
            else
            {
                Previous = _InterlockedCompareExchange64( Target(), Replacement, Comparand );
            }

            if ( Previous == Comparand )
            {
                return true;
            }

            Expected = __builtin_bit_cast( Type, Previous );

            return false;
#else
            return __atomic_compare_exchange(
                &Value,
                &Expected,
                &Desired,
                false,
                Internal::ToGnuOrder( Order ),
                Internal::ToGnuFailureOrder( Order )
            );
#endif
        }

        Type
        FetchAdd(
            _In_ DifferenceType Operand,
            _In_ MemoryOrder Order = MemoryOrder::SequentiallyConsistent
            ) noexcept
        requires( Internal::IsAtomicArithmetic< Type > )
        {
            return AddRaw( ScaleOperand( Operand ), Order );
        }

        Type
        FetchSub(
            _In_ DifferenceType Operand,
            _In_ MemoryOrder Order = MemoryOrder::SequentiallyConsistent
            ) noexcept
        requires( Internal::IsAtomicArithmetic< Type > )
        {
            using UnsignedType = MakeUnsigned< IntegerType >;

            const UnsignedType Magnitude = static_cast< UnsignedType >( ScaleOperand( Operand ) );

            return AddRaw( static_cast< IntegerType >( static_cast< UnsignedType >( 0 ) - Magnitude ), Order );
        }

        Type
        FetchAnd(
            _In_ Type Operand,
            _In_ MemoryOrder Order = MemoryOrder::SequentiallyConsistent
            ) noexcept
        requires( Internal::IsAtomicBitwise< Type > )
        {
#if defined( CRT_COMPILER_MSVC )
            UNREFERENCED_PARAMETER( Order );

            const IntegerType Mask = static_cast< IntegerType >( Operand );

            if constexpr ( sizeof( Type ) == 1 )
            {
                return static_cast< Type >( _InterlockedAnd8( Target(), Mask ) );
            }
            else if constexpr ( sizeof( Type ) == 2 )
            {
                return static_cast< Type >( _InterlockedAnd16( Target(), Mask ) );
            }
            else if constexpr ( sizeof( Type ) == 4 )
            {
                return static_cast< Type >( _InterlockedAnd( Target(), Mask ) );
            }
            else
            {
#if defined( CRT_ARCH_X86 )
                return static_cast< Type >( InterlockedAnd64( Target(), Mask ) );
#else
                return static_cast< Type >( _InterlockedAnd64( Target(), Mask ) );
#endif
            }
#else
            return __atomic_fetch_and( &Value, Operand, Internal::ToGnuOrder( Order ) );
#endif
        }

        Type
        FetchOr(
            _In_ Type Operand,
            _In_ MemoryOrder Order = MemoryOrder::SequentiallyConsistent
            ) noexcept
        requires( Internal::IsAtomicBitwise< Type > )
        {
#if defined( CRT_COMPILER_MSVC )
            UNREFERENCED_PARAMETER( Order );

            const IntegerType Mask = static_cast< IntegerType >( Operand );

            if constexpr ( sizeof( Type ) == 1 )
            {
                return static_cast< Type >( _InterlockedOr8( Target(), Mask ) );
            }
            else if constexpr ( sizeof( Type ) == 2 )
            {
                return static_cast< Type >( _InterlockedOr16( Target(), Mask ) );
            }
            else if constexpr ( sizeof( Type ) == 4 )
            {
                return static_cast< Type >( _InterlockedOr( Target(), Mask ) );
            }
            else
            {
#if defined( CRT_ARCH_X86 )
                return static_cast< Type >( InterlockedOr64( Target(), Mask ) );
#else
                return static_cast< Type >( _InterlockedOr64( Target(), Mask ) );
#endif
            }
#else
            return __atomic_fetch_or( &Value, Operand, Internal::ToGnuOrder( Order ) );
#endif
        }

        Type
        FetchXor(
            _In_ Type Operand,
            _In_ MemoryOrder Order = MemoryOrder::SequentiallyConsistent
            ) noexcept
        requires( Internal::IsAtomicBitwise< Type > )
        {
#if defined( CRT_COMPILER_MSVC )
            UNREFERENCED_PARAMETER( Order );

            const IntegerType Mask = static_cast< IntegerType >( Operand );

            if constexpr ( sizeof( Type ) == 1 )
            {
                return static_cast< Type >( _InterlockedXor8( Target(), Mask ) );
            }
            else if constexpr ( sizeof( Type ) == 2 )
            {
                return static_cast< Type >( _InterlockedXor16( Target(), Mask ) );
            }
            else if constexpr ( sizeof( Type ) == 4 )
            {
                return static_cast< Type >( _InterlockedXor( Target(), Mask ) );
            }
            else
            {
#if defined( CRT_ARCH_X86 )
                return static_cast< Type >( InterlockedXor64( Target(), Mask ) );
#else
                return static_cast< Type >( _InterlockedXor64( Target(), Mask ) );
#endif
            }
#else
            return __atomic_fetch_xor( &Value, Operand, Internal::ToGnuOrder( Order ) );
#endif
        }

    private:
        using IntegerType = Internal::AtomicInteger< Type >;

        [[nodiscard]]
        static constexpr IntegerType
        ScaleOperand(
            _In_ DifferenceType Operand
            ) noexcept
        {
            if constexpr ( IsPointer< Type > )
            {
                return static_cast< IntegerType >(
                    Operand * static_cast< SSIZE_T >( sizeof( RemovePointer< Type > ) )
                );
            }
            else
            {
                return static_cast< IntegerType >( Operand );
            }
        }

        Type
        AddRaw(
            _In_ IntegerType Operand,
            _In_ MemoryOrder Order
            ) noexcept
        {
#if defined( CRT_COMPILER_MSVC )
            UNREFERENCED_PARAMETER( Order );

            IntegerType Previous;

            if constexpr ( sizeof( Type ) == 1 )
            {
                Previous = _InterlockedExchangeAdd8( Target(), Operand );
            }
            else if constexpr ( sizeof( Type ) == 2 )
            {
                Previous = _InterlockedExchangeAdd16( Target(), Operand );
            }
            else if constexpr ( sizeof( Type ) == 4 )
            {
                Previous = _InterlockedExchangeAdd( Target(), Operand );
            }
            else
            {
#if defined( CRT_ARCH_X86 )
                Previous = InterlockedExchangeAdd64( Target(), Operand );
#else
                Previous = _InterlockedExchangeAdd64( Target(), Operand );
#endif
            }

            return __builtin_bit_cast( Type, Previous );
#else
            if constexpr ( IsPointer< Type > )
            {
                return __atomic_fetch_add( &Value, Operand, Internal::ToGnuOrder( Order ) );
            }
            else
            {
                return __atomic_fetch_add( &Value, static_cast< Type >( Operand ), Internal::ToGnuOrder( Order ) );
            }
#endif
        }

#if defined( CRT_COMPILER_MSVC )
        [[nodiscard]]
        volatile IntegerType*
        Target(
            VOID
            ) const noexcept
        {
            return reinterpret_cast< volatile IntegerType* >( const_cast< Type* >( &Value ) );
        }
#endif

        alignas( sizeof( Type ) ) Type Value;
    };
}
