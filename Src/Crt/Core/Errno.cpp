#include "Crt/Core/Errno.h"

#if defined( CRT_KERNEL_MODE )
static INT ErrorNumber;
#else
static thread_local INT ErrorNumber;
#endif

extern "C"
{
    INT*
    __cdecl
    _errno(
        VOID
        )
    {
        return &ErrorNumber;
    }

    INT
    __cdecl
    _set_errno(
        _In_ INT Value
        )
    {
        ErrorNumber = Value;

        return 0;
    }

    INT
    __cdecl
    _get_errno(
        _Out_ INT* Value
        )
    {
        if ( Value == nullptr )
        {
            return EINVAL;
        }

        *Value = ErrorNumber;

        return 0;
    }
}

CRT_IMPORT_POINTER( _errno );
CRT_IMPORT_POINTER( _set_errno );
CRT_IMPORT_POINTER( _get_errno );

VOID
Crt::SetErrno(
    _In_ INT Value
    ) noexcept
{
    ErrorNumber = Value;
}
