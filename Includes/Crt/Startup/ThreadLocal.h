#pragma once

#include "Crt/Core/Platform.h"

namespace Crt
{
#if defined( CRT_USER_MODE )
    VOID
    RunThreadLocalDestructors(
        VOID
        );
#endif
}
