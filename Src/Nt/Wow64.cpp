#include "Nt/Wow64.h"

USHORT
Nt::GetProcessMachine(
    VOID
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    return IoIs32bitProcess( nullptr ) != FALSE ? IMAGE_FILE_MACHINE_I386 : IMAGE_FILE_MACHINE_AMD64;
#elif defined( CRT_ARCH_X64 )
    return IMAGE_FILE_MACHINE_AMD64;
#else
    return IMAGE_FILE_MACHINE_I386;
#endif
}

USHORT
Nt::GetNativeMachine(
    VOID
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    return IMAGE_FILE_MACHINE_AMD64;
#else
    USHORT ProcessMachine = IMAGE_FILE_MACHINE_UNKNOWN;
    USHORT NativeMachine  = IMAGE_FILE_MACHINE_UNKNOWN;

    if ( IsWow64Process2( GetCurrentProcess(), &ProcessMachine, &NativeMachine ) == FALSE )
    {
        return Nt::GetProcessMachine();
    }

    return NativeMachine;
#endif
}

BOOLEAN
Nt::IsWow64Process(
    VOID
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    return IoIs32bitProcess( nullptr );
#else
    USHORT ProcessMachine = IMAGE_FILE_MACHINE_UNKNOWN;
    USHORT NativeMachine  = IMAGE_FILE_MACHINE_UNKNOWN;

    if ( IsWow64Process2( GetCurrentProcess(), &ProcessMachine, &NativeMachine ) == FALSE )
    {
        return FALSE;
    }

    return ProcessMachine != IMAGE_FILE_MACHINE_UNKNOWN ? TRUE : FALSE;
#endif
}
