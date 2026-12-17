#pragma once

#include "Crt/Core/Platform.h"

namespace Crt
{
    _Success_( return != FALSE )
    BOOLEAN
    ParseCommandLine(
        _In_z_ PCWSTR CommandLine,
        _Outptr_result_buffer_( *ArgumentCount + 1 ) PWSTR** Arguments,
        _Out_ INT* ArgumentCount
        );

    _Success_( return != FALSE )
    BOOLEAN
    ConvertArgumentsToNarrow(
        _In_reads_( ArgumentCount ) PWSTR* WideArguments,
        _In_ INT ArgumentCount,
        _Outptr_result_buffer_( ArgumentCount + 1 ) PSTR** NarrowArguments
        );
}
