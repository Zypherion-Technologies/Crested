#pragma once

#include "Crt/Memory/Memory.h"
#include "Crt/Memory/New.h"
#include "Std/Core/Utility.h"

namespace Std
{
    template< typename Type, typename... ArgumentTypes >
    constexpr Type*
    ConstructAt(
        _Out_ Type* Location,
        _In_ ArgumentTypes&&... Arguments
        )
    {
        return ::new ( static_cast< PVOID >( Location ) ) Type( Std::Forward< ArgumentTypes >( Arguments )... );
    }

    template< typename Type >
    constexpr VOID
    DestroyAt(
        _Inout_ Type* Location
        )
    {
        if constexpr ( !IsTriviallyDestructible< Type > )
        {
            Location->~Type();
        }
        else
        {
            UNREFERENCED_PARAMETER( Location );
        }
    }

    template< typename Type >
    constexpr VOID
    Destroy(
        _Inout_updates_( Count ) Type* First,
        _In_ SIZE_T Count
        )
    {
        if constexpr ( !IsTriviallyDestructible< Type > )
        {
            for ( SIZE_T Index = 0; Index < Count; Index++ )
            {
                First[ Index ].~Type();
            }
        }
        else
        {
            UNREFERENCED_PARAMETER( First );
            UNREFERENCED_PARAMETER( Count );
        }
    }

    template< typename Type >
    VOID
    UninitializedRelocate(
        _Inout_updates_( Count ) Type* Source,
        _In_ SIZE_T Count,
        _Out_writes_( Count ) Type* Destination
        )
    {
        if constexpr ( IsTriviallyCopyable< Type > )
        {
            if ( Count != 0 )
            {
                memcpy(
                    static_cast< PVOID >( Destination ),
                    static_cast< const VOID* >( Source ),
                    Count * sizeof( Type )
                );
            }
        }
        else
        {
            for ( SIZE_T Index = 0; Index < Count; Index++ )
            {
                ConstructAt( Destination + Index, Std::Move( Source[ Index ] ) );
                Source[ Index ].~Type();
            }
        }
    }

    template< typename Type >
    VOID
    UninitializedCopy(
        _In_reads_( Count ) const Type* Source,
        _In_ SIZE_T Count,
        _Out_writes_( Count ) Type* Destination
        )
    {
        if constexpr ( IsTriviallyCopyable< Type > )
        {
            if ( Count != 0 )
            {
                memcpy(
                    static_cast< PVOID >( Destination ),
                    static_cast< const VOID* >( Source ),
                    Count * sizeof( Type )
                );
            }
        }
        else
        {
            for ( SIZE_T Index = 0; Index < Count; Index++ )
            {
                ConstructAt( Destination + Index, Source[ Index ] );
            }
        }
    }

    template< typename Type >
    VOID
    UninitializedFill(
        _Out_writes_( Count ) Type* Destination,
        _In_ SIZE_T Count,
        _In_ const Type& Value
        )
    {
        for ( SIZE_T Index = 0; Index < Count; Index++ )
        {
            ConstructAt( Destination + Index, Value );
        }
    }

    template< typename Type >
    VOID
    UninitializedValueConstruct(
        _Out_writes_( Count ) Type* Destination,
        _In_ SIZE_T Count
        )
    {
        for ( SIZE_T Index = 0; Index < Count; Index++ )
        {
            ConstructAt( Destination + Index );
        }
    }
}
