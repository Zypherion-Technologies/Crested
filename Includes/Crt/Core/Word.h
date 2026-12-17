#pragma once

#include "Crt/Core/Platform.h"

namespace Crt
{
    template< typename Type >
    [[nodiscard]]
    CRT_FORCEINLINE
    Type
    LoadUnaligned(
        _In_reads_bytes_( sizeof( Type ) ) const VOID* Address
        ) noexcept
    {
#if defined( CRT_COMPILER_GNU_LIKE )
        typedef Type __attribute__( ( may_alias, aligned( 1 ) ) ) AliasType;

        return *static_cast< const AliasType* >( Address );
#else
        return *static_cast< const Type UNALIGNED* >( Address );
#endif
    }

    template< typename Type >
    CRT_FORCEINLINE
    VOID
    StoreUnaligned(
        _Out_writes_bytes_all_( sizeof( Type ) ) PVOID Address,
        _In_ Type Value
        ) noexcept
    {
#if defined( CRT_COMPILER_GNU_LIKE )
        typedef Type __attribute__( ( may_alias, aligned( 1 ) ) ) AliasType;

        *static_cast< AliasType* >( Address ) = Value;
#else
        *static_cast< Type UNALIGNED* >( Address ) = Value;
#endif
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    ULONG
    CountLeadingZeros64(
        _In_ ULONG64 Value
        ) noexcept
    {
#if defined( CRT_COMPILER_GNU_LIKE )
        return static_cast< ULONG >( __builtin_clzll( Value ) );
#elif defined( CRT_ARCH_X64 )
        unsigned long Index;

        _BitScanReverse64( &Index, Value );

        return 63 - Index;
#else
        unsigned long Index;

        if ( _BitScanReverse( &Index, static_cast< ULONG >( Value >> 32 ) ) )
        {
            return 31 - Index;
        }

        _BitScanReverse( &Index, static_cast< ULONG >( Value ) );

        return 63 - Index;
#endif
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    ULONG
    CountTrailingZeros64(
        _In_ ULONG64 Value
        ) noexcept
    {
#if defined( CRT_COMPILER_GNU_LIKE )
        return static_cast< ULONG >( __builtin_ctzll( Value ) );
#elif defined( CRT_ARCH_X64 )
        unsigned long Index;

        _BitScanForward64( &Index, Value );

        return Index;
#else
        unsigned long Index;

        if ( _BitScanForward( &Index, static_cast< ULONG >( Value ) ) )
        {
            return Index;
        }

        _BitScanForward( &Index, static_cast< ULONG >( Value >> 32 ) );

        return Index + 32;
#endif
    }

    [[nodiscard]]
    constexpr ULONG64
    MultiplyFull(
        _In_ ULONG64 Left,
        _In_ ULONG64 Right,
        _Out_ ULONG64& High
        ) noexcept
    {
#if defined( CRT_ARCH_X64 )
        if ( !__builtin_is_constant_evaluated() )
        {
#if defined( CRT_COMPILER_GNU_LIKE ) && !defined( CRT_ABI_MSVC )
            const unsigned __int128 Product = static_cast< unsigned __int128 >( Left ) * Right;

            High = static_cast< ULONG64 >( Product >> 64 );

            return static_cast< ULONG64 >( Product );
#else
            return _umul128( Left, Right, &High );
#endif
        }
#endif

        const ULONG64 LeftLow   = Left & 0xFFFFFFFF;
        const ULONG64 LeftHigh  = Left >> 32;
        const ULONG64 RightLow  = Right & 0xFFFFFFFF;
        const ULONG64 RightHigh = Right >> 32;
        const ULONG64 LowLow    = LeftLow * RightLow;
        const ULONG64 LowHigh   = LeftLow * RightHigh;
        const ULONG64 HighLow   = LeftHigh * RightLow;
        const ULONG64 HighHigh  = LeftHigh * RightHigh;
        const ULONG64 Middle    = ( LowLow >> 32 ) + ( LowHigh & 0xFFFFFFFF ) + ( HighLow & 0xFFFFFFFF );

        High = HighHigh + ( LowHigh >> 32 ) + ( HighLow >> 32 ) + ( Middle >> 32 );

        return ( Middle << 32 ) | ( LowLow & 0xFFFFFFFF );
    }
}
