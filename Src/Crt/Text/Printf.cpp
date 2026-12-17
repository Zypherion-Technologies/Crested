#include "Crt/Text/Stdio.h"

static constexpr SIZE_T Unlimited = static_cast< SIZE_T >( -1 );

static constexpr ULONG64 LegacyNullTermination = 1ULL << 0;
static constexpr ULONG64 StandardTermination   = 1ULL << 1;
static constexpr ULONG64 LegacyWideSpecifiers  = 1ULL << 2;

extern "C"
{
    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( vsprintf )(
        _Out_ PSTR Buffer,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vsprintf( LegacyNullTermination, Buffer, Unlimited, Format, nullptr, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( sprintf )(
        _Out_ PSTR Buffer,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( vsprintf )( Buffer, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( vsnprintf )(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vsprintf( StandardTermination, Buffer, Count, Format, nullptr, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( snprintf )(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( vsnprintf )( Buffer, Count, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _vsnprintf )(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vsprintf( LegacyNullTermination, Buffer, Count, Format, nullptr, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _snprintf )(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( _vsnprintf )( Buffer, Count, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _vscprintf )(
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vsprintf( StandardTermination, nullptr, 0, Format, nullptr, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _scprintf )(
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( _vscprintf )( Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( vsprintf_s )(
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vsprintf_s( 0, Buffer, Count, Format, nullptr, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( sprintf_s )(
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( vsprintf_s )( Buffer, Count, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _vsnprintf_s )(
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vsnprintf_s( 0, Buffer, Count, MaximumCount, Format, nullptr, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _snprintf_s )(
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( _vsnprintf_s )( Buffer, Count, MaximumCount, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( vswprintf )(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        const INT Result = __stdio_common_vswprintf( LegacyWideSpecifiers, Buffer, Count, Format, nullptr, Arguments );

        return Result < 0 ? -1 : Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( swprintf )(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( vswprintf )( Buffer, Count, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _vswprintf )(
        _Out_ PWSTR Buffer,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vswprintf(
            LegacyWideSpecifiers | LegacyNullTermination,
            Buffer,
            Unlimited,
            Format,
            nullptr,
            Arguments
        );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _swprintf )(
        _Out_ PWSTR Buffer,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( _vswprintf )( Buffer, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _vsnwprintf )(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vswprintf(
            LegacyWideSpecifiers | LegacyNullTermination,
            Buffer,
            Count,
            Format,
            nullptr,
            Arguments
        );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _snwprintf )(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( _vsnwprintf )( Buffer, Count, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _vscwprintf )(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vswprintf(
            LegacyWideSpecifiers | StandardTermination,
            nullptr,
            0,
            Format,
            nullptr,
            Arguments
        );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _scwprintf )(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( _vscwprintf )( Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( vswprintf_s )(
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vswprintf_s( LegacyWideSpecifiers, Buffer, Count, Format, nullptr, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( swprintf_s )(
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( vswprintf_s )( Buffer, Count, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _vsnwprintf_s )(
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vsnwprintf_s(
            LegacyWideSpecifiers,
            Buffer,
            Count,
            MaximumCount,
            Format,
            nullptr,
            Arguments
        );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( _snwprintf_s )(
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_ size_t MaximumCount,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( _vsnwprintf_s )( Buffer, Count, MaximumCount, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( vfprintf )(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vfprintf( 0, Stream, Format, nullptr, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( fprintf )(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( vfprintf )( Stream, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( vprintf )(
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return CRT_STDIO_NAME( vfprintf )( __acrt_iob_func( 1 ), Format, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( printf )(
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( vprintf )( Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( vfwprintf )(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vfwprintf( LegacyWideSpecifiers, Stream, Format, nullptr, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( fwprintf )(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( vfwprintf )( Stream, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( vwprintf )(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return CRT_STDIO_NAME( vfwprintf )( __acrt_iob_func( 1 ), Format, Arguments );
    }

    CRT_STDIO_DEFINITION
    INT
    __cdecl
    CRT_STDIO_NAME( wprintf )(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = CRT_STDIO_NAME( vwprintf )( Format, Arguments );

        va_end( Arguments );

        return Result;
    }

#if defined( CRT_ABI_GNU )
    INT
    __cdecl
    __mingw_vsprintf(
        _Out_ PSTR Buffer,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vsprintf( StandardTermination, Buffer, Unlimited, Format, nullptr, Arguments );
    }

    INT
    __cdecl
    __mingw_sprintf(
        _Out_ PSTR Buffer,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = __mingw_vsprintf( Buffer, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    INT
    __cdecl
    __mingw_vsnprintf(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vsprintf( StandardTermination, Buffer, Count, Format, nullptr, Arguments );
    }

    INT
    __cdecl
    __mingw_snprintf(
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = __mingw_vsnprintf( Buffer, Count, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    INT
    __cdecl
    __mingw_vfprintf(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vfprintf( 0, Stream, Format, nullptr, Arguments );
    }

    INT
    __cdecl
    __mingw_fprintf(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = __mingw_vfprintf( Stream, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    INT
    __cdecl
    __mingw_vprintf(
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_ va_list Arguments
        )
    {
        return __mingw_vfprintf( __acrt_iob_func( 1 ), Format, Arguments );
    }

    INT
    __cdecl
    __mingw_printf(
        _In_z_ _Printf_format_string_ PCSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = __mingw_vprintf( Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    INT
    __cdecl
    __mingw_vswprintf(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        const INT Result = __stdio_common_vswprintf( 0, Buffer, Count, Format, nullptr, Arguments );

        return Result < 0 ? -1 : Result;
    }

    INT
    __cdecl
    __mingw_swprintf(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = __mingw_vswprintf( Buffer, Count, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    INT
    __cdecl
    __mingw_vsnwprintf(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vswprintf( StandardTermination, Buffer, Count, Format, nullptr, Arguments );
    }

    INT
    __cdecl
    __mingw_snwprintf(
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = __mingw_vsnwprintf( Buffer, Count, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    INT
    __cdecl
    __mingw_vfwprintf(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return __stdio_common_vfwprintf( 0, Stream, Format, nullptr, Arguments );
    }

    INT
    __cdecl
    __mingw_fwprintf(
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = __mingw_vfwprintf( Stream, Format, Arguments );

        va_end( Arguments );

        return Result;
    }

    INT
    __cdecl
    __mingw_vwprintf(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_ va_list Arguments
        )
    {
        return __mingw_vfwprintf( __acrt_iob_func( 1 ), Format, Arguments );
    }

    INT
    __cdecl
    __mingw_wprintf(
        _In_z_ _Printf_format_string_ PCWSTR Format,
        ...
        )
    {
        va_list Arguments;
        va_start( Arguments, Format );

        const INT Result = __mingw_vwprintf( Format, Arguments );

        va_end( Arguments );

        return Result;
    }
#endif
}

CRT_IMPORT_POINTER( _snwprintf );
CRT_IMPORT_POINTER( _snprintf_s );
CRT_IMPORT_POINTER( _vsnprintf_s );
CRT_IMPORT_POINTER( _snwprintf_s );
CRT_IMPORT_POINTER( _vsnwprintf_s );
CRT_IMPORT_POINTER_OF( sprintf_s, INT( __cdecl* )( PSTR, size_t, PCSTR, ... ) );
CRT_IMPORT_POINTER_OF( vsprintf_s, INT( __cdecl* )( PSTR, size_t, PCSTR, va_list ) );
CRT_IMPORT_POINTER_OF( swprintf_s, INT( __cdecl* )( PWSTR, size_t, PCWSTR, ... ) );
CRT_IMPORT_POINTER_OF( vswprintf_s, INT( __cdecl* )( PWSTR, size_t, PCWSTR, va_list ) );
