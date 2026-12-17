#pragma once

#include "Crt/Memory/Heap.h"
#include "Std/Core/Limits.h"

namespace Std
{
    template< typename Type >
    class Allocator
    {
    public:
        static_assert( alignof( Type ) <= MEMORY_ALLOCATION_ALIGNMENT, "Over-aligned types are not supported." );

        static constexpr SIZE_T MaximumCount =
            static_cast< SIZE_T >( NumericLimits< SSIZE_T >::Maximum() ) / sizeof( Type );

        [[nodiscard]]
        static Type*
        Allocate(
            _In_ SIZE_T Count
            ) noexcept
        {
            if ( Count > MaximumCount )
            {
                return nullptr;
            }

            return static_cast< Type* >( malloc( Count * sizeof( Type ) ) );
        }

        static VOID
        Deallocate(
            _In_opt_ Type* Memory,
            _In_ SIZE_T Count
            ) noexcept
        {
            UNREFERENCED_PARAMETER( Count );

            free( Memory );
        }
    };
}
