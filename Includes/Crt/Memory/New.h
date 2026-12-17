#pragma once

#include "Crt/Memory/Heap.h"

#if !defined( __NOTHROW_T_DEFINED ) && !defined( _NEW ) && !defined( _LIBCPP_NEW )
#define __NOTHROW_T_DEFINED

namespace std
{
    struct nothrow_t
    {
        explicit nothrow_t(
            VOID
            ) = default;
    };

    extern const nothrow_t nothrow;
}

[[nodiscard]]
PVOID __cdecl
operator
new( _In_ size_t Size, _In_ const std::nothrow_t& Tag ) noexcept;

[[nodiscard]]
PVOID
__cdecl
operator new[](
    _In_ size_t Size,
    _In_ const std::nothrow_t& Tag
    ) noexcept;

VOID __cdecl
operator
delete( _In_opt_ PVOID Memory, _In_ const std::nothrow_t& Tag ) noexcept;

VOID
__cdecl
operator delete[](
    _In_opt_ PVOID Memory,
    _In_ const std::nothrow_t& Tag
    ) noexcept;

#endif

#if !defined( __PLACEMENT_NEW_INLINE ) && !defined( _NEW ) && !defined( _LIBCPP_NEW )
#define __PLACEMENT_NEW_INLINE

[[nodiscard]]
inline PVOID
__cdecl
operator new(
    _In_ size_t Size,
    _In_ PVOID Memory
    ) noexcept
{
    UNREFERENCED_PARAMETER( Size );

    return Memory;
}

inline VOID
__cdecl
operator delete(
    _In_ PVOID Object,
    _In_ PVOID Memory
    ) noexcept
{
    UNREFERENCED_PARAMETER( Object );
    UNREFERENCED_PARAMETER( Memory );
}

#endif

#if !defined( __PLACEMENT_VEC_NEW_INLINE ) && !defined( _NEW ) && !defined( _LIBCPP_NEW )
#define __PLACEMENT_VEC_NEW_INLINE

[[nodiscard]]
inline PVOID
__cdecl
operator new[](
    _In_ size_t Size,
    _In_ PVOID Memory
    ) noexcept
{
    UNREFERENCED_PARAMETER( Size );

    return Memory;
}

inline VOID
__cdecl
operator delete[](
    _In_ PVOID Object,
    _In_ PVOID Memory
    ) noexcept
{
    UNREFERENCED_PARAMETER( Object );
    UNREFERENCED_PARAMETER( Memory );
}

#endif
