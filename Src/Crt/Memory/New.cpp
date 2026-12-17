#include "Crt/Memory/New.h"

const std::nothrow_t std::nothrow{};

static PVOID
AllocateOrFail(
    _In_ size_t Size
    )
{
    PVOID Memory = malloc( Size != 0 ? Size : 1 );

#if defined( CRT_USER_MODE )
    if ( Memory == nullptr )
    {
        CRT_FAST_FAIL( FAST_FAIL_FATAL_APP_EXIT );
    }
#endif

    return Memory;
}

PVOID
__cdecl
operator new(
    _In_ size_t Size
    )
{
    return AllocateOrFail( Size );
}

PVOID
__cdecl
operator new[](
    _In_ size_t Size
    )
{
    return AllocateOrFail( Size );
}

VOID
__cdecl
operator delete(
    _In_opt_ PVOID Memory
    ) noexcept
{
    free( Memory );
}

VOID
__cdecl
operator delete[](
    _In_opt_ PVOID Memory
    ) noexcept
{
    free( Memory );
}

VOID
__cdecl
operator delete(
    _In_opt_ PVOID Memory,
    _In_ size_t Size
    ) noexcept
{
    UNREFERENCED_PARAMETER( Size );

    free( Memory );
}

VOID
__cdecl
operator delete[](
    _In_opt_ PVOID Memory,
    _In_ size_t Size
    ) noexcept
{
    UNREFERENCED_PARAMETER( Size );

    free( Memory );
}

PVOID
__cdecl
operator new(
    _In_ size_t Size,
    _In_ const std::nothrow_t& Tag
    ) noexcept
{
    UNREFERENCED_PARAMETER( Tag );

    return malloc( Size != 0 ? Size : 1 );
}

PVOID
__cdecl
operator new[](
    _In_ size_t Size,
    _In_ const std::nothrow_t& Tag
    ) noexcept
{
    UNREFERENCED_PARAMETER( Tag );

    return malloc( Size != 0 ? Size : 1 );
}

VOID
__cdecl
operator delete(
    _In_opt_ PVOID Memory,
    _In_ const std::nothrow_t& Tag
    ) noexcept
{
    UNREFERENCED_PARAMETER( Tag );

    free( Memory );
}

VOID
__cdecl
operator delete[](
    _In_opt_ PVOID Memory,
    _In_ const std::nothrow_t& Tag
    ) noexcept
{
    UNREFERENCED_PARAMETER( Tag );

    free( Memory );
}
