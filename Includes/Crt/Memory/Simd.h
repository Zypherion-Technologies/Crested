#pragma once

#include "Crt/Core/Platform.h"

extern "C"
{
    extern LONG CrtSimdLevel;

    SIZE_T
    __cdecl
    CrtFindByte(
        _In_reads_( Count ) const UCHAR* Buffer,
        _In_ UCHAR Value,
        _In_ SIZE_T Count
        );

    SIZE_T
    __cdecl
    CrtFindWide(
        _In_reads_( Count ) const WCHAR* Buffer,
        _In_ WCHAR Value,
        _In_ SIZE_T Count
        );

    SIZE_T
    __cdecl
    CrtFindLastByte(
        _In_reads_( Count ) const UCHAR* Buffer,
        _In_ UCHAR Value,
        _In_ SIZE_T Count
        );

    SIZE_T
    __cdecl
    CrtFindLastWide(
        _In_reads_( Count ) const WCHAR* Buffer,
        _In_ WCHAR Value,
        _In_ SIZE_T Count
        );

    SIZE_T
    __cdecl
    CrtNarrowLength(
        _In_z_ PCSTR String
        );

    SIZE_T
    __cdecl
    CrtWideLength(
        _In_z_ PCWSTR String
        );

    PCSTR
    __cdecl
    CrtFindNarrowCharacterOrEnd(
        _In_z_ PCSTR String,
        _In_ CHAR Character
        );

    PCWSTR
    __cdecl
    CrtFindWideCharacterOrEnd(
        _In_z_ PCWSTR String,
        _In_ WCHAR Character
        );

    INT
    __cdecl
    CrtCompareNarrow(
        _In_reads_or_z_( MaximumCount ) PCSTR Left,
        _In_reads_or_z_( MaximumCount ) PCSTR Right,
        _In_ SIZE_T MaximumCount
        );

    INT
    __cdecl
    CrtCompareWide(
        _In_reads_or_z_( MaximumCount ) PCWSTR Left,
        _In_reads_or_z_( MaximumCount ) PCWSTR Right,
        _In_ SIZE_T MaximumCount
        );

    INT
    __cdecl
    CrtCompareBytes(
        _In_reads_bytes_( Size ) const VOID* Left,
        _In_reads_bytes_( Size ) const VOID* Right,
        _In_ SIZE_T Size
        );

    INT
    __cdecl
    CrtCompareWideCharacters(
        _In_reads_( Count ) const WCHAR* Left,
        _In_reads_( Count ) const WCHAR* Right,
        _In_ SIZE_T Count
        );

    SIZE_T
    __cdecl
    CrtFindBytePair(
        _In_reads_( Count + Gap ) const UCHAR* Text,
        _In_ ULONG Pair,
        _In_ SIZE_T Count,
        _In_ SIZE_T Gap
        );

    SIZE_T
    __cdecl
    CrtFindWidePair(
        _In_reads_( Count + Gap ) const WCHAR* Text,
        _In_ ULONG Pair,
        _In_ SIZE_T Count,
        _In_ SIZE_T Gap
        );

    SIZE_T
    __cdecl
    CrtFindAnyByte(
        _In_reads_( Count ) const UCHAR* Buffer,
        _In_ ULONG Set,
        _In_ SIZE_T Count
        );

    PVOID
    __cdecl
    CrtMoveBytes(
        _Out_writes_bytes_all_( Size ) PVOID Destination,
        _In_reads_bytes_( Size ) const VOID* Source,
        _In_ SIZE_T Size
        );

    PVOID
    __cdecl
    CrtFillBytes(
        _Out_writes_bytes_all_( Size ) PVOID Destination,
        _In_ INT Value,
        _In_ SIZE_T Size
        );

    VOID
    __cdecl
    CrtReadCpuIdentification(
        _In_ ULONG Leaf,
        _In_ ULONG Subleaf,
        _Out_writes_( 4 ) ULONG* Registers
        );

    ULONG64
    __cdecl
    CrtReadExtendedControlRegister(
        _In_ ULONG Index
        );
}

namespace Crt
{
    enum class SimdLevel : ULONG
    {
        Sse2 = 1,
        Avx2 = 2
    };

    inline constexpr SIZE_T SubstringNotFound = static_cast< SIZE_T >( -1 );

    [[nodiscard]]
    SimdLevel
    GetSupportedSimdLevel(
        VOID
        ) noexcept;

    [[nodiscard]]
    SimdLevel
    GetSimdLevel(
        VOID
        ) noexcept;

    SimdLevel
    SetSimdLevel(
        _In_ SimdLevel Level
        ) noexcept;

    [[nodiscard]]
    PCSTR
    GetSimdLevelName(
        _In_ SimdLevel Level
        ) noexcept;

    [[nodiscard]]
    SIZE_T
    FindNarrowSubstring(
        _In_reads_( TextCount ) const CHAR* Text,
        _In_ SIZE_T TextCount,
        _In_reads_( PatternCount ) const CHAR* Pattern,
        _In_ SIZE_T PatternCount
        ) noexcept;

    [[nodiscard]]
    SIZE_T
    FindWideSubstring(
        _In_reads_( TextCount ) const WCHAR* Text,
        _In_ SIZE_T TextCount,
        _In_reads_( PatternCount ) const WCHAR* Pattern,
        _In_ SIZE_T PatternCount
        ) noexcept;

    [[nodiscard]]
    CRT_FORCEINLINE
    SIZE_T
    FindByte(
        _In_reads_( Count ) const UCHAR* Buffer,
        _In_ UCHAR Value,
        _In_ SIZE_T Count
        ) noexcept
    {
        return CrtFindByte( Buffer, Value, Count );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    SIZE_T
    FindWideCharacter(
        _In_reads_( Count ) const WCHAR* Buffer,
        _In_ WCHAR Value,
        _In_ SIZE_T Count
        ) noexcept
    {
        return CrtFindWide( Buffer, Value, Count );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    SIZE_T
    FindLastByte(
        _In_reads_( Count ) const UCHAR* Buffer,
        _In_ UCHAR Value,
        _In_ SIZE_T Count
        ) noexcept
    {
        return CrtFindLastByte( Buffer, Value, Count );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    SIZE_T
    FindLastWideCharacter(
        _In_reads_( Count ) const WCHAR* Buffer,
        _In_ WCHAR Value,
        _In_ SIZE_T Count
        ) noexcept
    {
        return CrtFindLastWide( Buffer, Value, Count );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    SIZE_T
    NarrowStringLength(
        _In_z_ PCSTR String
        ) noexcept
    {
        return CrtNarrowLength( String );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    SIZE_T
    WideStringLength(
        _In_z_ PCWSTR String
        ) noexcept
    {
        return CrtWideLength( String );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    PCSTR
    FindNarrowCharacterOrEnd(
        _In_z_ PCSTR String,
        _In_ CHAR Character
        ) noexcept
    {
        return CrtFindNarrowCharacterOrEnd( String, Character );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    PCWSTR
    FindWideCharacterOrEnd(
        _In_z_ PCWSTR String,
        _In_ WCHAR Character
        ) noexcept
    {
        return CrtFindWideCharacterOrEnd( String, Character );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    INT
    CompareNarrowStrings(
        _In_reads_or_z_( MaximumCount ) PCSTR Left,
        _In_reads_or_z_( MaximumCount ) PCSTR Right,
        _In_ SIZE_T MaximumCount
        ) noexcept
    {
        return CrtCompareNarrow( Left, Right, MaximumCount );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    INT
    CompareWideStrings(
        _In_reads_or_z_( MaximumCount ) PCWSTR Left,
        _In_reads_or_z_( MaximumCount ) PCWSTR Right,
        _In_ SIZE_T MaximumCount
        ) noexcept
    {
        return CrtCompareWide( Left, Right, MaximumCount );
    }

    [[nodiscard]]
    CRT_FORCEINLINE
    INT
    CompareWideCharacters(
        _In_reads_( Count ) const WCHAR* Left,
        _In_reads_( Count ) const WCHAR* Right,
        _In_ SIZE_T Count
        ) noexcept
    {
        return CrtCompareWideCharacters( Left, Right, Count );
    }
}
