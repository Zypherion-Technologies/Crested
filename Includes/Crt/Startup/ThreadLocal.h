#pragma once

#include "Crt/Core/Platform.h"
#include "Crt/Startup/Initializers.h"

namespace Crt
{
#if defined( CRT_USER_MODE )
    VOID
    RunThreadLocalDestructors(
        VOID
        );
#endif
}

#if defined( CRT_USER_MODE )
namespace Crt::Internal
{
#if defined( CRT_ABI_MSVC )
    struct ThreadLocalDestructorBlock
    {
        ThreadLocalDestructorBlock* Next;
        ULONG                       Count;
        Crt::VoidFunction           Functions[ 30 ];
    };
#else
    struct EmulatedThreadLocal
    {
        SIZE_T      Size;
        SIZE_T      Alignment;
        PVOID       Index;
        const VOID* Template;
    };

    struct ThreadLocalDestructor
    {
        VOID( __cdecl* Function )( PVOID );
        PVOID Argument;
    };

    struct ThreadLocalData
    {
        SIZE_T                 SlotCount;
        PVOID*                 Slots;
        SIZE_T                 DestructorCount;
        SIZE_T                 DestructorCapacity;
        ThreadLocalDestructor* Destructors;
    };
#endif
}
#endif
