#include "Crt/Text/Stdio.h"

#if defined( CRT_ABI_MSVC ) && defined( CRT_USER_MODE )
#include <corecrt_stdio_config.h>
#endif
#include "Crt/Core/Errno.h"
#include "Crt/Memory/Heap.h"
#include "Crt/Text/Console.h"
#include "Crt/Text/Format.h"

static constexpr INT    EndOfFile     = -1;
static constexpr USHORT WideEndOfFile = 0xFFFF;

static constexpr ULONG64 LegacyNullTermination = 1ULL << 0;
static constexpr ULONG64 StandardTermination   = 1ULL << 1;
static constexpr ULONG64 LegacyWideSpecifiers  = 1ULL << 2;

static PVOID StandardStreams[ 3 ];

static Crt::Internal::PrintfTermination
TerminationOf(
    _In_ ULONG64 Options
    )
{
    if ( ( Options & LegacyNullTermination ) != 0 )
    {
        return Crt::Internal::PrintfTermination::Legacy;
    }

    return ( Options & StandardTermination ) != 0 ? Crt::Internal::PrintfTermination::Standard
                                                  : Crt::Internal::PrintfTermination::Strict;
}

static ULONG
WideOptions(
    _In_ ULONG64 Options
    )
{
    return ( Options & LegacyWideSpecifiers ) != 0 ? 0 : Crt::Internal::FormatIsoWide;
}

static INT
ResultOf(
    _In_ SIZE_T Length
    )
{
    return Length > 0x7FFFFFFF ? -1 : static_cast< INT >( Length );
}

template< typename CharType >
static INT
FormatToBuffer(
    _Out_writes_opt_( Count ) CharType* Buffer,
    _In_ SIZE_T Count,
    _In_opt_z_ const CharType* Format,
    _In_ va_list Arguments,
    _In_ ULONG Options,
    _In_ Crt::Internal::PrintfTermination Mode
    )
{
    if ( Format == nullptr || ( Buffer == nullptr && Count != 0 ) )
    {
        Crt::SetErrno( EINVAL );
        return -1;
    }

    const SIZE_T Length =
        Crt::Internal::FormatCharacters( Buffer, Buffer != nullptr ? Count : 0, Format, Arguments, Options );
    const INT Result = ResultOf( Length );

    if ( Buffer == nullptr )
    {
        return Result;
    }

    if ( Length < Count )
    {
        Buffer[ Length ] = 0;
        return Result;
    }

    switch ( Mode )
    {
        case Crt::Internal::PrintfTermination::Standard:
            if ( Count != 0 )
            {
                Buffer[ Count - 1 ] = 0;
            }

            return Result;

        case Crt::Internal::PrintfTermination::Legacy:
            return Length == Count ? Result : -1;

        default:
            if ( Count == 0 )
            {
                return -1;
            }

            Buffer[ Count - 1 ] = 0;

            return -2;
    }
}

template< typename CharType >
static INT
FormatSecure(
    _Out_writes_( Count ) CharType* Buffer,
    _In_ SIZE_T Count,
    _In_ SIZE_T MaximumCount,
    _In_opt_z_ const CharType* Format,
    _In_ va_list Arguments,
    _In_ ULONG Options
    )
{
    constexpr SIZE_T Truncate = static_cast< SIZE_T >( -1 );

    if ( Format == nullptr || Buffer == nullptr || Count == 0 )
    {
        Crt::SetErrno( EINVAL );
        return -1;
    }

    const bool   Truncating = MaximumCount == Truncate || MaximumCount < Count;
    const SIZE_T Limit      = MaximumCount < Count - 1 ? MaximumCount : Count - 1;
    const SIZE_T Length     = Crt::Internal::FormatCharacters( Buffer, Limit, Format, Arguments, Options );

    if ( Length <= Limit )
    {
        Buffer[ Length ] = 0;
        return ResultOf( Length );
    }

    if ( Truncating )
    {
        Buffer[ Limit ] = 0;
        return -1;
    }

    Buffer[ 0 ] = 0;
    Crt::SetErrno( ERANGE );

    return -1;
}

template< typename CharType >
static INT
WriteFormatted(
    _In_ Crt::Stream Target,
    _In_opt_z_ const CharType* Format,
    _In_ va_list Arguments,
    _In_ ULONG Options
    )
{
    constexpr SIZE_T StackCapacity = 512;

    if ( Format == nullptr )
    {
        Crt::SetErrno( EINVAL );
        return -1;
    }

    CharType Stack[ StackCapacity ];
    va_list  Copy;

    va_copy( Copy, Arguments );

    const SIZE_T Length  = Crt::Internal::FormatCharacters( Stack, StackCapacity, Format, Arguments, Options );
    bool         Written = false;

    if ( Length <= StackCapacity )
    {
        Written = Crt::WriteText( Target, Stack, Length );
    }
    else
    {
        CharType* const Heap = static_cast< CharType* >( malloc( Length * sizeof( CharType ) ) );

        if ( Heap != nullptr )
        {
            static_cast< VOID >( Crt::Internal::FormatCharacters( Heap, Length, Format, Copy, Options ) );

            Written = Crt::WriteText( Target, Heap, Length );
            free( Heap );
        }
    }

    va_end( Copy );

    return Written ? ResultOf( Length ) : -1;
}

template< typename CharType >
static bool
WriteString(
    _In_ Crt::Stream Target,
    _In_opt_z_ const CharType* Text
    )
{
    if ( Text == nullptr )
    {
        Crt::SetErrno( EINVAL );
        return false;
    }

    SIZE_T Length = 0;

    while ( Text[ Length ] != 0 )
    {
        Length++;
    }

    return Crt::WriteText( Target, Text, Length );
}

static bool
StreamTarget(
    _In_opt_ const FILE* Stream,
    _Out_ Crt::Stream& Target
    )
{
    Target = Crt::Stream::Output;

    if ( Stream == reinterpret_cast< const FILE* >( &StandardStreams[ 1 ] ) )
    {
        return true;
    }

    if ( Stream == reinterpret_cast< const FILE* >( &StandardStreams[ 2 ] ) )
    {
        Target = Crt::Stream::Error;
        return true;
    }

    Crt::SetErrno( EINVAL );

    return false;
}

extern "C"
{
    FILE*
    __cdecl
    __acrt_iob_func(
        _In_ ULONG Index
        )
    {
        return Index < 3 ? reinterpret_cast< FILE* >( &StandardStreams[ Index ] ) : nullptr;
    }

    INT
    __cdecl
    puts(
        _In_z_ PCSTR Text
        )
    {
        if ( !WriteString( Crt::Stream::Output, Text ) || !Crt::WriteText( Crt::Stream::Output, "\n", 1 ) )
        {
            return EndOfFile;
        }

        return 0;
    }

    INT
    __cdecl
    _putws(
        _In_z_ PCWSTR Text
        )
    {
        if ( !WriteString( Crt::Stream::Output, Text ) || !Crt::WriteText( Crt::Stream::Output, L"\n", 1 ) )
        {
            return EndOfFile;
        }

        return 0;
    }

    INT
    __cdecl
    putchar(
        _In_ INT Character
        )
    {
        const CHAR Narrow = static_cast< CHAR >( Character );

        return Crt::WriteText( Crt::Stream::Output, &Narrow, 1 ) ? static_cast< UCHAR >( Narrow ) : EndOfFile;
    }

    USHORT
    __cdecl
    putwchar(
        _In_ WCHAR Character
        )
    {
        return Crt::WriteText( Crt::Stream::Output, &Character, 1 ) ? Character : WideEndOfFile;
    }

    INT
    __cdecl
    fputs(
        _In_z_ PCSTR Text,
        _Inout_ FILE* Stream
        )
    {
        Crt::Stream Target;

        return StreamTarget( Stream, Target ) && WriteString( Target, Text ) ? 0 : EndOfFile;
    }

    INT
    __cdecl
    fputws(
        _In_z_ PCWSTR Text,
        _Inout_ FILE* Stream
        )
    {
        Crt::Stream Target;

        return StreamTarget( Stream, Target ) && WriteString( Target, Text ) ? 0 : EndOfFile;
    }

    INT
    __cdecl
    fputc(
        _In_ INT Character,
        _Inout_ FILE* Stream
        )
    {
        Crt::Stream Target;
        const CHAR  Narrow = static_cast< CHAR >( Character );

        return StreamTarget( Stream, Target ) && Crt::WriteText( Target, &Narrow, 1 ) ? static_cast< UCHAR >( Narrow )
                                                                                      : EndOfFile;
    }

    USHORT
    __cdecl
    fputwc(
        _In_ WCHAR Character,
        _Inout_ FILE* Stream
        )
    {
        Crt::Stream Target;

        return StreamTarget( Stream, Target ) && Crt::WriteText( Target, &Character, 1 ) ? Character : WideEndOfFile;
    }

    INT
    __cdecl
    fflush(
        _Inout_opt_ FILE* Stream
        )
    {
        UNREFERENCED_PARAMETER( Stream );

        return 0;
    }

    INT
    __cdecl
    __stdio_common_vsprintf(
        _In_ ULONG64 Options,
        _Out_writes_opt_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        )
    {
        UNREFERENCED_PARAMETER( Locale );

        return FormatToBuffer( Buffer, Count, Format, Arguments, 0, TerminationOf( Options ) );
    }

    INT
    __cdecl
    __stdio_common_vswprintf(
        _In_ ULONG64 Options,
        _Out_writes_opt_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        )
    {
        UNREFERENCED_PARAMETER( Locale );

        return FormatToBuffer( Buffer, Count, Format, Arguments, WideOptions( Options ), TerminationOf( Options ) );
    }

    INT
    __cdecl
    __stdio_common_vsprintf_s(
        _In_ ULONG64 Options,
        _Out_writes_( Count ) PSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        )
    {
        UNREFERENCED_PARAMETER( Options );
        UNREFERENCED_PARAMETER( Locale );

        return FormatSecure( Buffer, Count, Count, Format, Arguments, 0 );
    }

    INT
    __cdecl
    __stdio_common_vswprintf_s(
        _In_ ULONG64 Options,
        _Out_writes_( Count ) PWSTR Buffer,
        _In_ size_t Count,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        )
    {
        UNREFERENCED_PARAMETER( Locale );

        return FormatSecure( Buffer, Count, Count, Format, Arguments, WideOptions( Options ) );
    }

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
        )
    {
        UNREFERENCED_PARAMETER( Options );
        UNREFERENCED_PARAMETER( Locale );

        return FormatSecure( Buffer, Count, MaximumCount, Format, Arguments, 0 );
    }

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
        )
    {
        UNREFERENCED_PARAMETER( Locale );

        return FormatSecure( Buffer, Count, MaximumCount, Format, Arguments, WideOptions( Options ) );
    }

    INT
    __cdecl
    __stdio_common_vfprintf(
        _In_ ULONG64 Options,
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        )
    {
        UNREFERENCED_PARAMETER( Options );
        UNREFERENCED_PARAMETER( Locale );

        Crt::Stream Target;

        if ( !StreamTarget( Stream, Target ) )
        {
            return -1;
        }

        return WriteFormatted( Target, Format, Arguments, 0 );
    }

    INT
    __cdecl
    __stdio_common_vfprintf_s(
        _In_ ULONG64 Options,
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        )
    {
        UNREFERENCED_PARAMETER( Options );
        UNREFERENCED_PARAMETER( Locale );

        Crt::Stream Target;

        if ( !StreamTarget( Stream, Target ) )
        {
            return -1;
        }

        return WriteFormatted( Target, Format, Arguments, 0 );
    }

    INT
    __cdecl
    __stdio_common_vfwprintf(
        _In_ ULONG64 Options,
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        )
    {
        UNREFERENCED_PARAMETER( Locale );

        Crt::Stream Target;

        if ( !StreamTarget( Stream, Target ) )
        {
            return -1;
        }

        return WriteFormatted( Target, Format, Arguments, WideOptions( Options ) );
    }

    INT
    __cdecl
    __stdio_common_vfwprintf_s(
        _In_ ULONG64 Options,
        _Inout_ FILE* Stream,
        _In_z_ _Printf_format_string_ PCWSTR Format,
        _In_opt_ PVOID Locale,
        _In_ va_list Arguments
        )
    {
        UNREFERENCED_PARAMETER( Locale );

        Crt::Stream Target;

        if ( !StreamTarget( Stream, Target ) )
        {
            return -1;
        }

        return WriteFormatted( Target, Format, Arguments, WideOptions( Options ) );
    }
}

#if defined( CRT_ABI_GNU )
static ULONG64 PrintfOptions = LegacyWideSpecifiers;
static ULONG64 ScanfOptions  = 1ULL << 1;

extern "C"
{
    ULONG64*
    __cdecl
    __local_stdio_printf_options(
        VOID
        )
    {
        return &PrintfOptions;
    }

    ULONG64*
    __cdecl
    __local_stdio_scanf_options(
        VOID
        )
    {
        return &ScanfOptions;
    }
}
#endif

VOID
Crt::InitializePrintfOptions(
    VOID
    )
{
#if defined( CRT_ABI_MSVC ) && defined( CRT_USER_MODE )
    *__local_stdio_printf_options() |= LegacyWideSpecifiers;
#endif
}

CRT_IMPORT_POINTER( __acrt_iob_func );
