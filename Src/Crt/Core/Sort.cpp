#include "Crt/Core/Sort.h"
#include "Crt/Core/Errno.h"
#include "Crt/Core/Word.h"

static constexpr SIZE_T InsertionLimit = 16;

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
static VOID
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

template< SIZE_T FixedSize, typename Comparer >
static VOID
InsertionSort(
    _In_ const Elements< FixedSize >& Range,
    _In_ SIZE_T Count,
    _In_ const Comparer& Compare
    )
{
    for ( SIZE_T Index = 1; Index < Count; Index++ )
    {
        for (
            SIZE_T Position = Index; Position > 0 && Compare( Range.At( Position - 1 ), Range.At( Position ) ) > 0;
            Position--
        )
        {
            Range.Swap( Position - 1, Position );
        }
    }
}

template< SIZE_T FixedSize, typename Comparer >
static VOID
SiftDown(
    _In_ const Elements< FixedSize >& Range,
    _In_ SIZE_T Root,
    _In_ SIZE_T Count,
    _In_ const Comparer& Compare
    )
{
    for ( ;; )
    {
        SIZE_T Child = 2 * Root + 1;

        if ( Child >= Count )
        {
            return;
        }

        if ( Child + 1 < Count && Compare( Range.At( Child ), Range.At( Child + 1 ) ) < 0 )
        {
            Child++;
        }

        if ( Compare( Range.At( Root ), Range.At( Child ) ) >= 0 )
        {
            return;
        }

        Range.Swap( Root, Child );
        Root = Child;
    }
}

template< SIZE_T FixedSize, typename Comparer >
static VOID
HeapSort(
    _In_ const Elements< FixedSize >& Range,
    _In_ SIZE_T Count,
    _In_ const Comparer& Compare
    )
{
    for ( SIZE_T Root = Count / 2; Root > 0; Root-- )
    {
        SiftDown( Range, Root - 1, Count, Compare );
    }

    for ( SIZE_T End = Count - 1; End > 0; End-- )
    {
        Range.Swap( 0, End );
        SiftDown( Range, 0, End, Compare );
    }
}

template< SIZE_T FixedSize, typename Comparer >
static VOID
ChoosePivot(
    _In_ const Elements< FixedSize >& Range,
    _In_ SIZE_T Count,
    _In_ const Comparer& Compare
    )
{
    SIZE_T Low    = 0;
    SIZE_T Middle = Count / 2;
    SIZE_T High   = Count - 1;

    if ( Compare( Range.At( Middle ), Range.At( Low ) ) < 0 )
    {
        const SIZE_T Index = Low;

        Low    = Middle;
        Middle = Index;
    }

    if ( Compare( Range.At( High ), Range.At( Middle ) ) < 0 )
    {
        Middle = High;

        if ( Compare( Range.At( Middle ), Range.At( Low ) ) < 0 )
        {
            Middle = Low;
        }
    }

    if ( Middle != 0 )
    {
        Range.Swap( 0, Middle );
    }
}

template< SIZE_T FixedSize, typename Comparer >
static SIZE_T
Partition(
    _In_ const Elements< FixedSize >& Range,
    _In_ SIZE_T Count,
    _In_ const Comparer& Compare
    )
{
    const UCHAR* const Pivot = Range.At( 0 );

    SIZE_T Left  = 1;
    SIZE_T Right = Count - 1;

    for ( ;; )
    {
        while ( Left <= Right && Compare( Range.At( Left ), Pivot ) < 0 )
        {
            Left++;
        }

        while ( Left <= Right && Compare( Range.At( Right ), Pivot ) > 0 )
        {
            Right--;
        }

        if ( Left >= Right )
        {
            break;
        }

        Range.Swap( Left, Right );
        Left++;
        Right--;
    }

    if ( Right != 0 )
    {
        Range.Swap( 0, Right );
    }

    return Right;
}

template< SIZE_T FixedSize, typename Comparer >
static VOID
IntroSort(
    _In_ Elements< FixedSize > Range,
    _In_ SIZE_T Count,
    _In_ const Comparer& Compare,
    _In_ ULONG DepthLimit
    )
{
    while ( Count > InsertionLimit )
    {
        if ( DepthLimit == 0 )
        {
            HeapSort( Range, Count, Compare );
            return;
        }

        DepthLimit--;

        ChoosePivot( Range, Count, Compare );

        const SIZE_T                Split      = Partition( Range, Count, Compare );
        const SIZE_T                LeftCount  = Split;
        const SIZE_T                RightCount = Count - Split - 1;
        const Elements< FixedSize > RightRange = { Range.At( Split + 1 ), Range.DynamicSize };

        if ( LeftCount < RightCount )
        {
            IntroSort( Range, LeftCount, Compare, DepthLimit );

            Range = RightRange;
            Count = RightCount;
        }
        else
        {
            IntroSort( RightRange, RightCount, Compare, DepthLimit );

            Count = LeftCount;
        }
    }

    InsertionSort( Range, Count, Compare );
}

template< typename Comparer >
static VOID
Sort(
    _Inout_updates_bytes_( Count* Size ) PVOID Base,
    _In_ SIZE_T Count,
    _In_ SIZE_T Size,
    _In_ const Comparer& Compare
    )
{
    if ( Count < 2 || Size == 0 )
    {
        return;
    }

    ULONG DepthLimit = 0;

    for ( SIZE_T Remaining = Count; Remaining > 1; Remaining >>= 1 )
    {
        DepthLimit += 2;
    }

    UCHAR* const Bytes = static_cast< UCHAR* >( Base );

    switch ( Size )
    {
        case sizeof( ULONG ):
            IntroSort( Elements< sizeof( ULONG ) >{ Bytes, Size }, Count, Compare, DepthLimit );
            break;

        case sizeof( ULONG64 ):
            IntroSort( Elements< sizeof( ULONG64 ) >{ Bytes, Size }, Count, Compare, DepthLimit );
            break;

        default:
            IntroSort( Elements< 0 >{ Bytes, Size }, Count, Compare, DepthLimit );
            break;
    }
}

template< typename Comparer >
static PVOID
Search(
    _In_ const VOID* Key,
    _In_reads_bytes_( Count* Size ) const VOID* Base,
    _In_ SIZE_T Count,
    _In_ SIZE_T Size,
    _In_ const Comparer& Compare
    )
{
    const UCHAR* const Bytes = static_cast< const UCHAR* >( Base );
    const UCHAR* const Probe = static_cast< const UCHAR* >( Key );

    SIZE_T Low  = 0;
    SIZE_T High = Count;

    while ( Low < High )
    {
        const SIZE_T       Middle  = Low + ( High - Low ) / 2;
        const UCHAR* const Element = Bytes + Middle * Size;
        const INT          Order   = Compare( Probe, Element );

        if ( Order == 0 )
        {
            return const_cast< UCHAR* >( Element );
        }

        if ( Order < 0 )
        {
            High = Middle;
        }
        else
        {
            Low = Middle + 1;
        }
    }

    return nullptr;
}

static bool
ValidArguments(
    _In_opt_ const VOID* Base,
    _In_ SIZE_T Count,
    _In_ SIZE_T Size,
    _In_opt_ const VOID* Compare
    )
{
    if (
        Count != 0                                                                                           &&
        ( Base == nullptr || Size == 0 || Compare == nullptr || Count > static_cast< SIZE_T >( -1 ) / Size )
       )
    {
        Crt::SetErrno( EINVAL );
        return false;
    }

    return true;
}

extern "C"
{
    VOID
    __cdecl
    qsort(
        _Inout_updates_bytes_( Count* Size ) PVOID Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareRoutine Compare
        )
    {
        if ( ValidArguments( Base, Count, Size, reinterpret_cast< const VOID* >( Compare ) ) )
        {
            Sort( Base, Count, Size, PlainCompare{ Compare } );
        }
    }

    VOID
    __cdecl
    qsort_s(
        _Inout_updates_bytes_( Count* Size ) PVOID Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareContextRoutine Compare,
        _In_opt_ PVOID Context
        )
    {
        if ( ValidArguments( Base, Count, Size, reinterpret_cast< const VOID* >( Compare ) ) )
        {
            Sort( Base, Count, Size, ContextCompare{ Compare, Context } );
        }
    }

    PVOID
    __cdecl
    bsearch(
        _In_ const VOID* Key,
        _In_reads_bytes_( Count* Size ) const VOID* Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareRoutine Compare
        )
    {
        if ( Key == nullptr || !ValidArguments( Base, Count, Size, reinterpret_cast< const VOID* >( Compare ) ) )
        {
            return nullptr;
        }

        return Search( Key, Base, Count, Size, PlainCompare{ Compare } );
    }

    PVOID
    __cdecl
    bsearch_s(
        _In_ const VOID* Key,
        _In_reads_bytes_( Count* Size ) const VOID* Base,
        _In_ size_t Count,
        _In_ size_t Size,
        _In_ CrtCompareContextRoutine Compare,
        _In_opt_ PVOID Context
        )
    {
        if ( Key == nullptr || !ValidArguments( Base, Count, Size, reinterpret_cast< const VOID* >( Compare ) ) )
        {
            return nullptr;
        }

        return Search( Key, Base, Count, Size, ContextCompare{ Compare, Context } );
    }
}

CRT_IMPORT_POINTER( qsort_s );
CRT_IMPORT_POINTER( bsearch_s );
