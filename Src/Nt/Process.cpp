#include "Nt/Process.h"

PTEB
Nt::CurrentTeb(
    VOID
    ) noexcept
{
    return NtCurrentTeb();
}

PPEB
Nt::CurrentPeb(
    VOID
    ) noexcept
{
    return NtCurrentTeb()->ProcessEnvironmentBlock;
}

Nt::ProcessEnvironmentBlock*
Nt::CurrentProcessEnvironmentBlock(
    VOID
    ) noexcept
{
    return reinterpret_cast< Nt::ProcessEnvironmentBlock* >( NtCurrentTeb()->ProcessEnvironmentBlock );
}
