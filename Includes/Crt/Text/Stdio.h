#pragma once

#include "Crt/Core/Platform.h"

typedef struct _iobuf FILE;

#if defined( CRT_ABI_MSVC )
#define CRT_STDIO_NAME( Name ) CrtStdio_##Name
#if defined( CRT_ARCH_X86 )
#define CRT_STDIO_ALTERNATE( Name ) __pragma( comment( linker, "/alternatename:_" #Name "=_CrtStdio_" #Name ) )
#else
#define CRT_STDIO_ALTERNATE( Name ) __pragma( comment( linker, "/alternatename:" #Name "=CrtStdio_" #Name ) )
#endif
#define CRT_STDIO_DEFINITION
#else
#define CRT_STDIO_NAME( Name ) Name
#define CRT_STDIO_ALTERNATE( Name )
#define CRT_STDIO_DEFINITION inline __attribute__( ( used ) )
#endif

extern "C"
{
    INT
    __cdecl
    __stdio_common_vsprintf(
        _In_ ULONG64 Options,
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    __stdio_common_vswprintf(
        _In_ ULONG64 Options,
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    __stdio_common_vsprintf_s(
        _In_ ULONG64 Options,
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    __stdio_common_vswprintf_s(
        _In_ ULONG64 Options,
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    __stdio_common_vsnprintf_s(
        _In_ ULONG64 Options,
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    __stdio_common_vsnwprintf_s(
        _In_ ULONG64 Options,
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    __stdio_common_vfprintf(
        _In_ ULONG64 Options,
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    __stdio_common_vfwprintf(
        _In_ ULONG64 Options,
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        );

    FILE*
    __cdecl
    __acrt_iob_func(
        _In_ ULONG Index
        );

    INT
    __cdecl
    puts(
        _In_z_ PCSTR Text
        );

    INT
    __cdecl
    _putws(
        _In_z_ PCWSTR Text
        );

    INT
    __cdecl
    putchar(
        _In_ INT Character
        );

    USHORT
    __cdecl
    putwchar(
        _In_ WCHAR Character
        );

    INT
    __cdecl
    fputs(
        _In_z_ PCSTR Text,
        _Inout_ FILE* Stream
        );

    INT
    __cdecl
    fputws(
        _In_z_ PCWSTR Text,
        _Inout_ FILE* Stream
        );

    INT
    __cdecl
    fputc(
        _In_ INT Character,
        _Inout_ FILE* Stream
        );

    USHORT
    __cdecl
    fputwc(
        _In_ WCHAR Character,
        _Inout_ FILE* Stream
        );

    INT
    __cdecl
    fflush(
        _Inout_opt_ FILE* Stream
        );

    INT
    __cdecl
    vsprintf(
        _Out_ PSTR Buffer,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    sprintf(
        _Out_ PSTR Buffer,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );

    INT
    __cdecl
    vsnprintf(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    snprintf(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );

    INT
    __cdecl
    _vsnprintf(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    _snprintf(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );

    INT
    __cdecl
    _vscprintf(
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    _scprintf(
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );

    INT
    __cdecl
    vsprintf_s(
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    sprintf_s(
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );

    INT
    __cdecl
    _vsnprintf_s(
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    _snprintf_s(
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );

    INT
    __cdecl
    vswprintf(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    swprintf(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        );

    INT
    __cdecl
    _vswprintf(
        _Out_ PWSTR Buffer,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    _swprintf(
        _Out_ PWSTR Buffer,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        );

    INT
    __cdecl
    _vsnwprintf(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    _snwprintf(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        );

    INT
    __cdecl
    _vscwprintf(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    _scwprintf(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        );

    INT
    __cdecl
    vswprintf_s(
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    swprintf_s(
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        );

    INT
    __cdecl
    _vsnwprintf_s(
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    _snwprintf_s(
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        );

    INT
    __cdecl
    vfprintf(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    fprintf(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );

    INT
    __cdecl
    vprintf(
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    printf(
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        );

    INT
    __cdecl
    vfwprintf(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    fwprintf(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        );

    INT
    __cdecl
    vwprintf(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        );

    INT
    __cdecl
    wprintf(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        );

#if defined( CRT_ABI_MSVC )
    INT __cdecl
    CRT_STDIO_NAME( vsprintf )( _Out_ PSTR Buffer, _In_z_ _Printf_format_string_ PCSTR Format, _In_ va_list Arguments );

    INT __cdecl
    CRT_STDIO_NAME( sprintf )( _Out_ PSTR Buffer, _In_z_ _Printf_format_string_ PCSTR Format, ... );

    INT __cdecl
    CRT_STDIO_NAME( vsnprintf )(
        _Out_writes_opt_( Count ) PSTR      Buffer,
        _In_ size_t                         Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list                        Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( snprintf )(
        _Out_writes_opt_( Count ) PSTR      Buffer,
        _In_ size_t                         Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
    );

    INT __cdecl
    CRT_STDIO_NAME( _vsnprintf )(
        _Out_writes_opt_( Count ) PSTR      Buffer,
        _In_ size_t                         Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list                        Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( _snprintf )(
        _Out_writes_opt_( Count ) PSTR      Buffer,
        _In_ size_t                         Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
    );

    INT __cdecl
    CRT_STDIO_NAME( _vscprintf )( _In_z_ _Printf_format_string_ PCSTR Format, _In_ va_list Arguments );

    INT __cdecl
    CRT_STDIO_NAME( _scprintf )( _In_z_ _Printf_format_string_ PCSTR Format, ... );

    INT __cdecl
    CRT_STDIO_NAME( vsprintf_s )(
        _Out_writes_( Count ) PSTR          Buffer,
        _In_ size_t                         Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list                        Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( sprintf_s )(
        _Out_writes_( Count ) PSTR          Buffer,
        _In_ size_t                         Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
    );

    INT __cdecl
    CRT_STDIO_NAME( _vsnprintf_s )(
        _Out_writes_( Count ) PSTR          Buffer,
        _In_ size_t                         Count,
        _In_ size_t                         MaximumCount,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list                        Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( _snprintf_s )(
        _Out_writes_( Count ) PSTR          Buffer,
        _In_ size_t                         Count,
        _In_ size_t                         MaximumCount,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
    );

    INT __cdecl
    CRT_STDIO_NAME( vswprintf )(
        _Out_writes_opt_( Count ) PWSTR      Buffer,
        _In_ size_t                          Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list                         Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( swprintf )(
        _Out_writes_opt_( Count ) PWSTR      Buffer,
        _In_ size_t                          Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
    );

    INT __cdecl
    CRT_STDIO_NAME( _vswprintf )(
        _Out_ PWSTR                          Buffer,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list                         Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( _swprintf )( _Out_ PWSTR Buffer, _In_z_ _Printf_format_string_ PCWSTR Format, ... );

    INT __cdecl
    CRT_STDIO_NAME( _vsnwprintf )(
        _Out_writes_opt_( Count ) PWSTR      Buffer,
        _In_ size_t                          Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list                         Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( _snwprintf )(
        _Out_writes_opt_( Count ) PWSTR      Buffer,
        _In_ size_t                          Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
    );

    INT __cdecl
    CRT_STDIO_NAME( _vscwprintf )( _In_z_ _Printf_format_string_ PCWSTR Format, _In_ va_list Arguments );

    INT __cdecl
    CRT_STDIO_NAME( _scwprintf )( _In_z_ _Printf_format_string_ PCWSTR Format, ... );

    INT __cdecl
    CRT_STDIO_NAME( vswprintf_s )(
        _Out_writes_( Count ) PWSTR          Buffer,
        _In_ size_t                          Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list                         Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( swprintf_s )(
        _Out_writes_( Count ) PWSTR          Buffer,
        _In_ size_t                          Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
    );

    INT __cdecl
    CRT_STDIO_NAME( _vsnwprintf_s )(
        _Out_writes_( Count ) PWSTR          Buffer,
        _In_ size_t                          Count,
        _In_ size_t                          MaximumCount,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list                         Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( _snwprintf_s )(
        _Out_writes_( Count ) PWSTR          Buffer,
        _In_ size_t                          Count,
        _In_ size_t                          MaximumCount,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
    );

    INT __cdecl
    CRT_STDIO_NAME( vfprintf )(
        _Inout_ FILE*                       Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list                        Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( fprintf )( _Inout_ FILE* Stream, _In_z_ _Printf_format_string_ PCSTR Format, ... );

    INT __cdecl
    CRT_STDIO_NAME( vprintf )( _In_z_ _Printf_format_string_ PCSTR Format, _In_ va_list Arguments );

    INT __cdecl
    CRT_STDIO_NAME( printf )( _In_z_ _Printf_format_string_ PCSTR Format, ... );

    INT __cdecl
    CRT_STDIO_NAME( vfwprintf )(
        _Inout_ FILE*                        Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list                         Arguments
    );

    INT __cdecl
    CRT_STDIO_NAME( fwprintf )( _Inout_ FILE* Stream, _In_z_ _Printf_format_string_ PCWSTR Format, ... );

    INT __cdecl
    CRT_STDIO_NAME( vwprintf )( _In_z_ _Printf_format_string_ PCWSTR Format, _In_ va_list Arguments );

    INT __cdecl
    CRT_STDIO_NAME( wprintf )( _In_z_ _Printf_format_string_ PCWSTR Format, ... );
#endif
}

CRT_STDIO_ALTERNATE(
    vsprintf
)
CRT_STDIO_ALTERNATE(
    sprintf
)
CRT_STDIO_ALTERNATE(
    vsnprintf
)
CRT_STDIO_ALTERNATE(
    snprintf
)
CRT_STDIO_ALTERNATE(
    _vsnprintf
)
CRT_STDIO_ALTERNATE(
    _snprintf
)
CRT_STDIO_ALTERNATE(
    _vscprintf
)
CRT_STDIO_ALTERNATE(
    _scprintf
)
CRT_STDIO_ALTERNATE(
    vsprintf_s
)
CRT_STDIO_ALTERNATE(
    sprintf_s
)
CRT_STDIO_ALTERNATE(
    _vsnprintf_s
)
CRT_STDIO_ALTERNATE(
    _snprintf_s
)
CRT_STDIO_ALTERNATE(
    vswprintf
)
CRT_STDIO_ALTERNATE(
    swprintf
)
CRT_STDIO_ALTERNATE(
    _vswprintf
)
CRT_STDIO_ALTERNATE(
    _swprintf
)
CRT_STDIO_ALTERNATE(
    _vsnwprintf
)
CRT_STDIO_ALTERNATE(
    _snwprintf
)
CRT_STDIO_ALTERNATE(
    _vscwprintf
)
CRT_STDIO_ALTERNATE(
    _scwprintf
)
CRT_STDIO_ALTERNATE(
    vswprintf_s
)
CRT_STDIO_ALTERNATE(
    swprintf_s
)
CRT_STDIO_ALTERNATE(
    _vsnwprintf_s
)
CRT_STDIO_ALTERNATE(
    _snwprintf_s
)
CRT_STDIO_ALTERNATE(
    vfprintf
)
CRT_STDIO_ALTERNATE(
    fprintf
)
CRT_STDIO_ALTERNATE(
    vprintf
)
CRT_STDIO_ALTERNATE(
    printf
)
CRT_STDIO_ALTERNATE(
    vfwprintf
)
CRT_STDIO_ALTERNATE(
    fwprintf
)
CRT_STDIO_ALTERNATE(
    vwprintf
)
CRT_STDIO_ALTERNATE(
    wprintf
)

namespace Crt::Internal
{
    enum class PrintfTermination : UCHAR
    {
        Standard,
        Legacy,
        Strict
    };
}

namespace Crt
{
    VOID
    InitializePrintfOptions(
        VOID
        );
}
