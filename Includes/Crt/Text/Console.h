#pragma once

#include "Crt/Core/Platform.h"

namespace Crt
{
#if defined( CRT_KERNEL_MODE )
    inline constexpr SIZE_T DebugPrintChunk = 480;
    inline constexpr ULONG  DebugPrintLevel = DPFLTR_INFO_LEVEL;
#endif

    enum class Stream : UCHAR
    {
        Output,
        Error
    };

    bool
    WriteText(
        _In_ Stream Target,
        _In_reads_( Length ) PCSTR Text,
        _In_ SIZE_T Length
        );

    bool
    WriteText(
        _In_ Stream Target,
        _In_reads_( Length ) PCWSTR Text,
        _In_ SIZE_T Length
        );

    VOID
    WriteConsoleText(
        _In_reads_( Length ) PCSTR Text,
        _In_ SIZE_T Length
        );

    VOID
    PrintV(
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    VOID
    __cdecl
    Print(
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );
}
