#include "Crt/Memory/Simd.h"

extern "C"
{
    LONG CrtSimdLevel = 0;
}

static LONG SupportedSimdLevel;

static LONG
ReadLevel(
    _In_ const volatile LONG* Address
    ) noexcept
{
    return *Address;
}

static LONG
DetectSimdLevel(
    VOID
    ) noexcept
{
#if defined( CRT_USER_MODE )
    constexpr ULONG   OsSavesExtendedState = 1UL << 27;
    constexpr ULONG   AvxSupported         = 1UL << 28;
    constexpr ULONG   Avx2Supported        = 1UL << 5;
    constexpr ULONG64 YmmStateEnabled      = 0x6;

    ULONG Registers[ 4 ];

    CrtReadCpuIdentification( 0, 0, Registers );

    if ( Registers[ 0 ] >= 7 )
    {
        CrtReadCpuIdentification( 1, 0, Registers );

        if (
            ( Registers[ 2 ] & ( OsSavesExtendedState | AvxSupported ) ) == ( OsSavesExtendedState | AvxSupported ) &&
            ( CrtReadExtendedControlRegister( 0 ) & YmmStateEnabled ) == YmmStateEnabled
           )
        {
            CrtReadCpuIdentification( 7, 0, Registers );

            if ( ( Registers[ 1 ] & Avx2Supported ) != 0 )
            {
                return static_cast< LONG >( Crt::SimdLevel::Avx2 );
            }
        }
    }
#endif

    return static_cast< LONG >( Crt::SimdLevel::Sse2 );
}

Crt::SimdLevel
Crt::GetSupportedSimdLevel(
    VOID
    ) noexcept
{
    LONG Level = ReadLevel( &SupportedSimdLevel );

    if ( Level == 0 )
    {
        Level = DetectSimdLevel();

        InterlockedCompareExchange( &SupportedSimdLevel, Level, 0 );
    }

    return static_cast< SimdLevel >( Level );
}

Crt::SimdLevel
Crt::GetSimdLevel(
    VOID
    ) noexcept
{
    const LONG Level = ReadLevel( &CrtSimdLevel );

    if ( Level != 0 )
    {
        return static_cast< SimdLevel >( Level );
    }

    InterlockedCompareExchange( &CrtSimdLevel, static_cast< LONG >( GetSupportedSimdLevel() ), 0 );

    return static_cast< SimdLevel >( ReadLevel( &CrtSimdLevel ) );
}

Crt::SimdLevel
Crt::SetSimdLevel(
    _In_ SimdLevel Level
    ) noexcept
{
    const SimdLevel Supported = GetSupportedSimdLevel();
    const SimdLevel Previous  = GetSimdLevel();

    if ( Level > Supported )
    {
        Level = Supported;
    }

    if ( Level < SimdLevel::Sse2 )
    {
        Level = SimdLevel::Sse2;
    }

    InterlockedExchange( &CrtSimdLevel, static_cast< LONG >( Level ) );

    return Previous;
}

PCSTR
Crt::GetSimdLevelName(
    _In_ SimdLevel Level
    ) noexcept
{
    return Level == SimdLevel::Avx2 ? "AVX2" : "SSE2";
}

SIZE_T
Crt::FindNarrowSubstring(
    _In_reads_( TextCount ) const CHAR* Text,
    _In_ SIZE_T TextCount,
    _In_reads_( PatternCount ) const CHAR* Pattern,
    _In_ SIZE_T PatternCount
    ) noexcept
{
    if ( PatternCount == 0 )
    {
        return 0;
    }

    if ( PatternCount > TextCount )
    {
        return SubstringNotFound;
    }

    const UCHAR* Bytes  = reinterpret_cast< const UCHAR* >( Text );
    const UCHAR* Needle = reinterpret_cast< const UCHAR* >( Pattern );

    if ( PatternCount == 1 )
    {
        const SIZE_T Index = CrtFindByte( Bytes, Needle[ 0 ], TextCount );

        return Index < TextCount ? Index : SubstringNotFound;
    }

    const SIZE_T Candidates = TextCount - PatternCount + 1;
    const SIZE_T Gap        = PatternCount - 1;
    const ULONG  Pair       = Needle[ 0 ] | ( static_cast< ULONG >( Needle[ Gap ] ) << 8 );

    for ( SIZE_T Start = 0; Start < Candidates; )
    {
        const SIZE_T Found = Start + CrtFindBytePair( Bytes + Start, Pair, Candidates - Start, Gap );

        if ( Found >= Candidates )
        {
            break;
        }

        if ( PatternCount == 2 || CrtCompareBytes( Bytes + Found + 1, Needle + 1, PatternCount - 2 ) == 0 )
        {
            return Found;
        }

        Start = Found + 1;
    }

    return SubstringNotFound;
}

SIZE_T
Crt::FindWideSubstring(
    _In_reads_( TextCount ) const WCHAR* Text,
    _In_ SIZE_T TextCount,
    _In_reads_( PatternCount ) const WCHAR* Pattern,
    _In_ SIZE_T PatternCount
    ) noexcept
{
    if ( PatternCount == 0 )
    {
        return 0;
    }

    if ( PatternCount > TextCount )
    {
        return SubstringNotFound;
    }

    if ( PatternCount == 1 )
    {
        const SIZE_T Index = CrtFindWide( Text, Pattern[ 0 ], TextCount );

        return Index < TextCount ? Index : SubstringNotFound;
    }

    const SIZE_T Candidates = TextCount - PatternCount + 1;
    const SIZE_T Gap        = PatternCount - 1;
    const ULONG  Pair       = Pattern[ 0 ] | ( static_cast< ULONG >( Pattern[ Gap ] ) << 16 );

    for ( SIZE_T Start = 0; Start < Candidates; )
    {
        const SIZE_T Found = Start + CrtFindWidePair( Text + Start, Pair, Candidates - Start, Gap );

        if ( Found >= Candidates )
        {
            break;
        }

        if ( PatternCount == 2 || CrtCompareWideCharacters( Text + Found + 1, Pattern + 1, PatternCount - 2 ) == 0 )
        {
            return Found;
        }

        Start = Found + 1;
    }

    return SubstringNotFound;
}

[[maybe_unused]]
static const Crt::SimdLevel InitialSimdLevel = Crt::GetSimdLevel();
