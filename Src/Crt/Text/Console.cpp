#include "Crt/Text/Console.h"
#include "Crt/Memory/Heap.h"
#include "Crt/Text/Format.h"

#if defined( CRT_USER_MODE )

static HANDLE
StreamHandle(
    _In_ Crt::Stream Target
    )
{
    return GetStdHandle( Target == Crt::Stream::Error ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE );
}

static bool
IsConsole(
    _In_ HANDLE Handle
    )
{
    DWORD Mode = 0;

    return GetConsoleMode( Handle, &Mode ) != FALSE;
}

static bool
WriteBytes(
    _In_ HANDLE Handle,
    _In_reads_( Length ) PCSTR Text,
    _In_ SIZE_T Length
    )
{
    while ( Length != 0 )
    {
        const DWORD Chunk   = Length > MAXDWORD ? MAXDWORD : static_cast< DWORD >( Length );
        DWORD       Written = 0;

        if ( WriteFile( Handle, Text, Chunk, &Written, nullptr ) == FALSE || Written == 0 )
        {
            return false;
        }

        Text   += Written;
        Length -= Written;
    }

    return true;
}

static bool
WriteUnits(
    _In_ HANDLE Handle,
    _In_reads_( Length ) PCWSTR Text,
    _In_ SIZE_T Length
    )
{
    while ( Length != 0 )
    {
        const DWORD Chunk   = Length > 0x4000 ? 0x4000 : static_cast< DWORD >( Length );
        DWORD       Written = 0;

        if ( WriteConsoleW( Handle, Text, Chunk, &Written, nullptr ) == FALSE || Written == 0 )
        {
            return false;
        }

        Text   += Written;
        Length -= Written;
    }

    return true;
}

#endif

bool
Crt::WriteText(
    _In_ Stream Target,
    _In_reads_( Length ) PCSTR Text,
    _In_ SIZE_T Length
    )
{
#if defined( CRT_KERNEL_MODE )
    UNREFERENCED_PARAMETER( Target );

    while ( Length != 0 )
    {
        const ULONG Chunk = Length > Crt::DebugPrintChunk ? static_cast< ULONG >( Crt::DebugPrintChunk )
                                                          : static_cast< ULONG >( Length );

        DbgPrintEx( DPFLTR_IHVDRIVER_ID, Crt::DebugPrintLevel, "%.*s", static_cast< INT >( Chunk ), Text );

        Text   += Chunk;
        Length -= Chunk;
    }

    return true;
#else
    const HANDLE Handle = StreamHandle( Target );

    if ( Handle == nullptr || Handle == INVALID_HANDLE_VALUE )
    {
        return false;
    }

    if ( !IsConsole( Handle ) )
    {
        return WriteBytes( Handle, Text, Length );
    }

    WCHAR       Buffer[ 256 ];
    SIZE_T      Used   = 0;
    PCSTR       Cursor = Text;
    const PCSTR End    = Text + Length;

    while ( Cursor < End )
    {
        CHAR         Sequence[ 5 ] = {};
        const SIZE_T Available = static_cast< SIZE_T >( End - Cursor ) < 4 ? static_cast< SIZE_T >( End - Cursor ) : 4;

        for ( SIZE_T Index = 0; Index < Available; Index++ )
        {
            Sequence[ Index ] = Cursor[ Index ];
        }

        PCSTR       Next      = Sequence;
        const ULONG CodePoint = Crt::Internal::DecodeUtf8( &Next );

        Cursor += Next - Sequence;
        Used   += Crt::Internal::EncodeUtf16( CodePoint, Buffer + Used );

        if ( Used >= sizeof( Buffer ) / sizeof( Buffer[ 0 ] ) - 2 )
        {
            if ( !WriteUnits( Handle, Buffer, Used ) )
            {
                return false;
            }

            Used = 0;
        }
    }

    return WriteUnits( Handle, Buffer, Used );
#endif
}

bool
Crt::WriteText(
    _In_ Stream Target,
    _In_reads_( Length ) PCWSTR Text,
    _In_ SIZE_T Length
    )
{
#if defined( CRT_USER_MODE )
    const HANDLE Handle = StreamHandle( Target );

    if ( Handle == nullptr || Handle == INVALID_HANDLE_VALUE )
    {
        return false;
    }

    if ( IsConsole( Handle ) )
    {
        return WriteUnits( Handle, Text, Length );
    }
#endif

    CHAR         Buffer[ 256 ];
    SIZE_T       Used   = 0;
    PCWSTR       Cursor = Text;
    const PCWSTR End    = Text + Length;

    while ( Cursor < End )
    {
        WCHAR  Pair[ 3 ] = { Cursor[ 0 ], Cursor + 1 < End ? Cursor[ 1 ] : L'\0', L'\0' };
        PCWSTR Next      = Pair;

        if ( Pair[ 0 ] == L'\0' )
        {
            Buffer[ Used++ ] = '\0';
            Cursor++;
        }
        else
        {
            const ULONG CodePoint = Crt::Internal::DecodeUtf16( &Next );

            Cursor += Next - Pair;
            Used   += Crt::Internal::EncodeUtf8( CodePoint, Buffer + Used );
        }

        if ( Used >= sizeof( Buffer ) - 4 )
        {
#if defined( CRT_USER_MODE )
            if ( !WriteBytes( Handle, Buffer, Used ) )
            {
                return false;
            }
#else
            Crt::WriteText( Target, Buffer, Used );
#endif
            Used = 0;
        }
    }

#if defined( CRT_USER_MODE )
    return WriteBytes( Handle, Buffer, Used );
#else
    return Crt::WriteText( Target, Buffer, Used );
#endif
}

VOID
Crt::WriteConsoleText(
    _In_reads_( Length ) PCSTR Text,
    _In_ SIZE_T Length
    )
{
    static_cast< VOID >( Crt::WriteText( Stream::Output, Text, Length ) );
}

VOID
Crt::PrintV(
    _In_z_ _Printf_format_string_ PCSTR Format,
    _In_ va_list Arguments
    )
{
    CHAR    StackBuffer[ 512 ];
    va_list ArgumentsCopy;

    va_copy( ArgumentsCopy, Arguments );

    const SIZE_T Length = Crt::FormatStringV( StackBuffer, sizeof( StackBuffer ), Format, Arguments );

    if ( Length < sizeof( StackBuffer ) )
    {
        Crt::WriteConsoleText( StackBuffer, Length );
    }
    else
    {
        PSTR HeapBuffer = static_cast< PSTR >( malloc( Length + 1 ) );

        if ( HeapBuffer != nullptr )
        {
            const SIZE_T Written = Crt::FormatStringV( HeapBuffer, Length + 1, Format, ArgumentsCopy );

            Crt::WriteConsoleText( HeapBuffer, Written < Length ? Written : Length );
            free( HeapBuffer );
        }
    }

    va_end( ArgumentsCopy );
}

VOID __cdecl Crt::Print(
    _In_z_ _Printf_format_string_ PCSTR Format,
    ...
)
{
    va_list Arguments;
    va_start( Arguments, Format );

    Crt::PrintV( Format, Arguments );

    va_end( Arguments );
}
