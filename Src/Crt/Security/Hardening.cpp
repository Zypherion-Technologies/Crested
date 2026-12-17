#include "Crt/Security/Hardening.h"
#include "Crt/Text/Console.h"

#if defined( CRT_KERNEL_MODE )
static volatile LONG FailureMode = static_cast< LONG >( Crt::RangeFailureMode::ReportAndContinue );
#else
static volatile LONG FailureMode = static_cast< LONG >( Crt::RangeFailureMode::FailFast );
#endif

static volatile LONG FailureCount;

bool
Crt::ReportRangeFailure(
    VOID
    ) noexcept
{
    constexpr LONG ReportedFailures = 16;

    PVOID Caller = CRT_RETURN_ADDRESS();

    if ( FailureMode == static_cast< LONG >( RangeFailureMode::FailFast ) )
    {
        CRT_FAST_FAIL( FAST_FAIL_RANGE_CHECK_FAILURE );
    }

    if ( InterlockedIncrement( &FailureCount ) <= ReportedFailures )
    {
        Crt::Print( "Custom: index or state check failed in the code at %p; a substitute element was used\n", Caller );
    }

    return false;
}

Crt::RangeFailureMode
Crt::SetRangeFailureMode(
    _In_ RangeFailureMode Mode
    ) noexcept
{
    return static_cast< RangeFailureMode >( InterlockedExchange( &FailureMode, static_cast< LONG >( Mode ) ) );
}

Crt::RangeFailureMode
Crt::GetRangeFailureMode(
    VOID
    ) noexcept
{
    return static_cast< RangeFailureMode >( FailureMode );
}

ULONG
Crt::GetRangeFailureCount(
    VOID
    ) noexcept
{
    return static_cast< ULONG >( FailureCount );
}
