#pragma once

#include "Crt/Core/Platform.h"
#include "Crt/Core/Word.h"

extern "C"
{
    typedef INT( __cdecl* CrtCompareRoutine )( const VOID* Left, const VOID* Right );
    typedef INT( __cdecl* CrtCompareContextRoutine )( PVOID Context, const VOID* Left, const VOID* Right );

#if defined( CRT_ABI_MSVC )
    VOID
    __cdecl
    qsort(
        _Inout_updates_bytes_( Count* Size ) PVOID Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareRoutine Compare
        );

    VOID
    __cdecl
    qsort_s(
        _Inout_updates_bytes_( Count* Size ) PVOID Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareContextRoutine Compare,
        _In_opt_ PVOID Context
        );

    _Check_return_ PVOID
    __cdecl
    bsearch(
        _In_ const VOID* Key,
        _In_reads_bytes_( Count * Size ) const VOID* Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareRoutine Compare
        );

    _Check_return_ PVOID
    __cdecl
    bsearch_s(
        _In_ const VOID* Key,
        _In_reads_bytes_( Count * Size ) const VOID* Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareContextRoutine Compare,
        _In_opt_ PVOID Context
        );
#endif
}

namespace Crt::Internal
{
    struct PlainCompare
    {
        CrtCompareRoutine Routine;

        INT
        operator()(
            _In_ const UCHAR* Left,
            _In_ const UCHAR* Right
            ) const
        {
            return Routine( Left, Right );
        }
    };

    struct ContextCompare
    {
        CrtCompareContextRoutine Routine;
        PVOID                    Context;

        INT
        operator()(
            _In_ const UCHAR* Left,
            _In_ const UCHAR* Right
            ) const
        {
            return Routine( Context, Left, Right );
        }
    };

    template< typename Word >
    inline VOID
    SwapWord(
        _Inout_ UCHAR* Left,
        _Inout_ UCHAR* Right
        )
    {
        const Word Value = Crt::LoadUnaligned< Word >( Left );

        Crt::StoreUnaligned( Left, Crt::LoadUnaligned< Word >( Right ) );
        Crt::StoreUnaligned( Right, Value );
    }

    template< SIZE_T FixedSize >
    struct Elements
    {
        UCHAR* Base;
        SIZE_T DynamicSize;

        SIZE_T
        Size(
            VOID
            ) const
        {
            return FixedSize != 0 ? FixedSize : DynamicSize;
        }

        UCHAR*
        At(
            _In_ SIZE_T Index
            ) const
        {
            return Base + Index * Size();
        }

        VOID
        Swap(
            _In_ SIZE_T LeftIndex,
            _In_ SIZE_T RightIndex
            ) const
        {
            UCHAR* const Left  = At( LeftIndex );
            UCHAR* const Right = At( RightIndex );

            if constexpr ( FixedSize == sizeof( ULONG ) )
            {
                SwapWord< ULONG >( Left, Right );
            }
            else if constexpr ( FixedSize == sizeof( ULONG64 ) )
            {
                SwapWord< ULONG64 >( Left, Right );
            }
            else
            {
                const SIZE_T Count = Size();
                SIZE_T       Index = 0;

                for ( ; Index + sizeof( ULONG_PTR ) <= Count; Index += sizeof( ULONG_PTR ) )
                {
                    SwapWord< ULONG_PTR >( Left + Index, Right + Index );
                }

                for ( ; Index < Count; Index++ )
                {
                    const UCHAR Value = Left[ Index ];

                    Left[ Index ]  = Right[ Index ];
                    Right[ Index ] = Value;
                }
            }
        }
    };
}
