#pragma once

#include "Crt/Core/Platform.h"

namespace Crt
{
    enum class RangeFailureMode : ULONG
    {
        FailFast,
        ReportAndContinue
    };

    CRT_NOINLINE
    bool
    ReportRangeFailure(
        VOID
        ) noexcept;

    RangeFailureMode
    SetRangeFailureMode(
        _In_ RangeFailureMode Mode
        ) noexcept;

    [[nodiscard]]
    RangeFailureMode
    GetRangeFailureMode(
        VOID
        ) noexcept;

    [[nodiscard]]
    ULONG
    GetRangeFailureCount(
        VOID
        ) noexcept;

    template< typename Type >
    struct RangeSubstituteStorage
    {
        alignas( Type ) static inline UCHAR Bytes[ sizeof( Type ) ] = {};
    };

    template< typename Type >
    [[nodiscard]]
    Type&
    RangeSubstitute(
        VOID
        ) noexcept
    {
        return *reinterpret_cast< Type* >( RangeSubstituteStorage< Type >::Bytes );
    }
}

#if defined( CRT_NO_HARDENING )
#define CRT_CHECK_RANGE( Condition ) true
#else
#define CRT_CHECK_RANGE( Condition ) ( CRT_LIKELY( Condition ) || Crt::ReportRangeFailure() )
#endif
