#include "Crt/Startup/CommandLine.h"
#include "Crt/Memory/Heap.h"

static BOOLEAN
IsArgumentSeparator(
    _In_ WCHAR Character
    )
{
    return Character == L' ' || Character == L'\t';
}

static VOID
AppendCharacter(
    _Out_writes_opt_( *Length + 1 ) PWCHAR Buffer,
    _Inout_ SIZE_T* Length,
    _In_ WCHAR Character
    )
{
    if ( Buffer != nullptr )
    {
        Buffer[ *Length ] = Character;
    }

    *Length += 1;
}

static VOID
AppendBackslashes(
    _Out_writes_opt_( *Length + Count ) PWCHAR Buffer,
    _Inout_ SIZE_T* Length,
    _In_ SIZE_T Count
    )
{
    for ( SIZE_T Index = 0; Index < Count; Index++ )
    {
        AppendCharacter( Buffer, Length, L'\\' );
    }
}

static SIZE_T
SplitCommandLine(
    _In_z_ PCWSTR CommandLine,
    _Out_writes_opt_( *ArgumentCount ) PWSTR* Arguments,
    _Out_opt_ PWCHAR Buffer,
    _Out_ INT* ArgumentCount
    )
{
    PCWSTR Current = CommandLine;
    SIZE_T Length  = 0;
    INT    Count   = 0;

    if ( Arguments != nullptr )
    {
        Arguments[ Count ] = Buffer + Length;
    }

    Count++;

    BOOLEAN NameInQuotes = FALSE;

    while ( *Current != L'\0' && ( NameInQuotes != FALSE || IsArgumentSeparator( *Current ) == FALSE ) )
    {
        if ( *Current == L'"' )
        {
            NameInQuotes = NameInQuotes != FALSE ? FALSE : TRUE;
        }
        else
        {
            AppendCharacter( Buffer, &Length, *Current );
        }

        Current++;
    }

    AppendCharacter( Buffer, &Length, L'\0' );

    for ( ;; )
    {
        while ( IsArgumentSeparator( *Current ) != FALSE )
        {
            Current++;
        }

        if ( *Current == L'\0' )
        {
            break;
        }

        if ( Arguments != nullptr )
        {
            Arguments[ Count ] = Buffer + Length;
        }

        Count++;

        BOOLEAN InQuotes = FALSE;

        for ( ;; )
        {
            SIZE_T Backslashes = 0;

            while ( *Current == L'\\' )
            {
                Backslashes++;
                Current++;
            }

            if ( *Current == L'"' )
            {
                AppendBackslashes( Buffer, &Length, Backslashes / 2 );

                if ( ( Backslashes % 2 ) != 0 )
                {
                    AppendCharacter( Buffer, &Length, L'"' );
                    Current++;
                }
                else if ( InQuotes != FALSE && Current[ 1 ] == L'"' )
                {
                    AppendCharacter( Buffer, &Length, L'"' );
                    Current += 2;
                }
                else
                {
                    InQuotes = InQuotes == FALSE;
                    Current++;
                }

                continue;
            }

            AppendBackslashes( Buffer, &Length, Backslashes );

            if ( *Current == L'\0' || ( InQuotes == FALSE && IsArgumentSeparator( *Current ) != FALSE ) )
            {
                break;
            }

            AppendCharacter( Buffer, &Length, *Current );
            Current++;
        }

        AppendCharacter( Buffer, &Length, L'\0' );
    }

    *ArgumentCount = Count;

    return Length;
}

BOOLEAN
Crt::ParseCommandLine(
    _In_z_ PCWSTR CommandLine,
    _Outptr_result_buffer_( *ArgumentCount + 1 ) PWSTR** Arguments,
    _Out_ INT* ArgumentCount
    )
{
    INT          Count          = 0;
    const SIZE_T CharacterCount = SplitCommandLine( CommandLine, nullptr, nullptr, &Count );
    const SIZE_T TableSize      = ( static_cast< SIZE_T >( Count ) + 1 ) * sizeof( PWSTR );
    PVOID        Block          = malloc( TableSize + CharacterCount * sizeof( WCHAR ) );

    *Arguments     = nullptr;
    *ArgumentCount = 0;

    if ( Block == nullptr )
    {
        return FALSE;
    }

    PWSTR* Table  = static_cast< PWSTR* >( Block );
    PWCHAR Buffer = reinterpret_cast< PWCHAR >( static_cast< PUCHAR >( Block ) + TableSize );

    SplitCommandLine( CommandLine, Table, Buffer, &Count );

    Table[ Count ] = nullptr;

    *Arguments     = Table;
    *ArgumentCount = Count;

    return TRUE;
}

BOOLEAN
Crt::ConvertArgumentsToNarrow(
    _In_reads_( ArgumentCount ) PWSTR* WideArguments,
    _In_ INT ArgumentCount,
    _Outptr_result_buffer_( ArgumentCount + 1 ) PSTR** NarrowArguments
    )
{
    SIZE_T CharacterCount = 0;

    *NarrowArguments = nullptr;

    for ( INT Index = 0; Index < ArgumentCount; Index++ )
    {
        const INT Length = WideCharToMultiByte( CP_ACP, 0, WideArguments[ Index ], -1, nullptr, 0, nullptr, nullptr );

        if ( Length <= 0 )
        {
            return FALSE;
        }

        CharacterCount += static_cast< SIZE_T >( Length );
    }

    const SIZE_T TableSize = ( static_cast< SIZE_T >( ArgumentCount ) + 1 ) * sizeof( PSTR );
    PVOID        Block     = malloc( TableSize + CharacterCount );

    if ( Block == nullptr )
    {
        return FALSE;
    }

    PSTR*  Table  = static_cast< PSTR* >( Block );
    PSTR   Buffer = static_cast< PSTR >( Block ) + TableSize;
    SIZE_T Offset = 0;

    for ( INT Index = 0; Index < ArgumentCount; Index++ )
    {
        const INT Length = WideCharToMultiByte(
            CP_ACP,
            0,
            WideArguments[ Index ],
            -1,
            Buffer + Offset,
            static_cast< INT >( CharacterCount - Offset ),
            nullptr,
            nullptr
        );

        if ( Length <= 0 )
        {
            free( Block );
            return FALSE;
        }

        Table[ Index ]  = Buffer + Offset;
        Offset         += static_cast< SIZE_T >( Length );
    }

    Table[ ArgumentCount ] = nullptr;
    *NarrowArguments       = Table;

    return TRUE;
}
