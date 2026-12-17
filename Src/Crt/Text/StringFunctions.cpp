#include "Crt/Core/Errno.h"
#include "Crt/Memory/Heap.h"
#include "Crt/Memory/Simd.h"
#include "Crt/Text/String.h"

#if defined( CRT_COMPILER_MSVC )
#pragma function( strcpy, strcat, wcscpy, wcscat, strncpy, wcsncpy )
#endif

static constexpr INT CompareError = 0x7FFFFFFF;

template< typename CharType >
struct UnsignedCharacter
{
    using Type = UCHAR;
};

template<>
struct UnsignedCharacter< WCHAR >
{
    using Type = WCHAR;
};

template< typename CharType >
using MakeUnsignedCharacter = typename UnsignedCharacter< CharType >::Type;

static SIZE_T
StringLength(
    _In_z_ PCSTR String
    )
{
    return Crt::NarrowStringLength( String );
}

static SIZE_T
StringLength(
    _In_z_ PCWSTR String
    )
{
    return Crt::WideStringLength( String );
}

static SIZE_T
BoundedLength(
    _In_reads_or_z_( Maximum ) PCSTR String,
    _In_ SIZE_T Maximum
    )
{
    return Crt::FindByte( reinterpret_cast< const UCHAR* >( String ), 0, Maximum );
}

static SIZE_T
BoundedLength(
    _In_reads_or_z_( Maximum ) PCWSTR String,
    _In_ SIZE_T Maximum
    )
{
    return Crt::FindWideCharacter( String, L'\0', Maximum );
}

template< typename CharType >
static VOID
CopyCharacters(
    _Out_writes_( Count ) CharType* Destination,
    _In_reads_( Count ) const CharType* Source,
    _In_ SIZE_T Count
    )
{
    CrtMoveBytes( Destination, Source, Count * sizeof( CharType ) );
}

template< typename CharType >
static CharType*
CopyString(
    _Out_ CharType* Destination,
    _In_z_ const CharType* Source
    )
{
    CopyCharacters( Destination, Source, StringLength( Source ) + 1 );

    return Destination;
}

template< typename CharType >
static CharType*
CopyBounded(
    _Out_writes_( Count ) CharType* Destination,
    _In_reads_or_z_( Count ) const CharType* Source,
    _In_ SIZE_T Count
    )
{
    const SIZE_T Length = BoundedLength( Source, Count );

    CopyCharacters( Destination, Source, Length );
    CrtFillBytes( Destination + Length, 0, ( Count - Length ) * sizeof( CharType ) );

    return Destination;
}

template< typename CharType >
static CharType*
AppendBounded(
    _Inout_z_ CharType* Destination,
    _In_reads_or_z_( Count ) const CharType* Source,
    _In_ SIZE_T Count
    )
{
    CharType* const End    = Destination + StringLength( Destination );
    const SIZE_T    Length = BoundedLength( Source, Count );

    CopyCharacters( End, Source, Length );
    End[ Length ] = 0;

    return Destination;
}

template< typename CharType >
static INT
Fail(
    _Out_writes_opt_( Size ) CharType* Destination,
    _In_ SIZE_T Size,
    _In_ INT Error
    )
{
    if ( Destination != nullptr && Size != 0 )
    {
        Destination[ 0 ] = 0;
    }

    Crt::SetErrno( Error );

    return Error;
}

template< typename CharType >
static INT
CopyChecked(
    _Out_writes_opt_( Size ) CharType* Destination,
    _In_ SIZE_T Size,
    _In_opt_z_ const CharType* Source
    )
{
    if ( Destination == nullptr || Size == 0 || Source == nullptr )
    {
        return Fail( Destination, Size, EINVAL );
    }

    const SIZE_T Length = BoundedLength( Source, Size );

    if ( Length == Size )
    {
        return Fail( Destination, Size, ERANGE );
    }

    CopyCharacters( Destination, Source, Length );
    Destination[ Length ] = 0;

    return 0;
}

template< typename CharType >
static INT
PlaceChecked(
    _Inout_updates_( Size ) CharType* Destination,
    _In_ SIZE_T Size,
    _In_ SIZE_T Start,
    _In_z_ const CharType* Source,
    _In_ SIZE_T Count,
    _In_ bool Truncating
    )
{
    const SIZE_T Available = Size - Start;
    const SIZE_T Length    = BoundedLength( Source, Count < Available ? Count : Available );

    if ( Length < Available )
    {
        CopyCharacters( Destination + Start, Source, Length );
        Destination[ Start + Length ] = 0;

        return 0;
    }

    if ( !Truncating )
    {
        return Fail( Destination, Size, ERANGE );
    }

    CopyCharacters( Destination + Start, Source, Available - 1 );
    Destination[ Size - 1 ] = 0;

    return Crt::TruncatedResult;
}

template< typename CharType >
static INT
CopyCountChecked(
    _Out_writes_opt_( Size ) CharType* Destination,
    _In_ SIZE_T Size,
    _In_opt_z_ const CharType* Source,
    _In_ SIZE_T Count
    )
{
    if ( Count == 0 && Destination == nullptr && Size == 0 )
    {
        return 0;
    }

    if ( Destination == nullptr || Size == 0 )
    {
        return Fail( Destination, Size, EINVAL );
    }

    if ( Count == 0 )
    {
        Destination[ 0 ] = 0;
        return 0;
    }

    if ( Source == nullptr )
    {
        return Fail( Destination, Size, EINVAL );
    }

    return PlaceChecked( Destination, Size, 0, Source, Count, Count == Crt::Truncate );
}

template< typename CharType >
static INT
AppendChecked(
    _Inout_updates_opt_( Size ) CharType* Destination,
    _In_ SIZE_T Size,
    _In_opt_z_ const CharType* Source,
    _In_ SIZE_T Count,
    _In_ bool Whole = false
    )
{
    if ( Count == 0 && Destination == nullptr && Size == 0 )
    {
        return 0;
    }

    if ( Destination == nullptr || Size == 0 )
    {
        return Fail( Destination, Size, EINVAL );
    }

    const SIZE_T Start = BoundedLength( Destination, Size );

    if ( Start == Size )
    {
        return Fail( Destination, Size, EINVAL );
    }

    if ( Source == nullptr )
    {
        return Fail( Destination, Size, EINVAL );
    }

    return PlaceChecked( Destination, Size, Start, Source, Count, !Whole && Count == Crt::Truncate );
}

template< typename CharType >
static ULONG
FoldCase(
    _In_ CharType Character
    )
{
    const ULONG Value = static_cast< ULONG >( static_cast< MakeUnsignedCharacter< CharType > >( Character ) );

    return Value - 'A' < 26 ? Value + ( 'a' - 'A' ) : Value;
}

template< typename CharType >
static INT
CompareIgnoringCase(
    _In_opt_z_ const CharType* Left,
    _In_opt_z_ const CharType* Right,
    _In_ SIZE_T Count
    )
{
    if ( Count == 0 )
    {
        return 0;
    }

    if ( Left == nullptr || Right == nullptr )
    {
        Crt::SetErrno( EINVAL );
        return CompareError;
    }

    for ( SIZE_T Index = 0; Index < Count; Index++ )
    {
        const ULONG LeftValue  = FoldCase( Left[ Index ] );
        const ULONG RightValue = FoldCase( Right[ Index ] );

        if ( LeftValue != RightValue || LeftValue == 0 )
        {
            return static_cast< INT >( LeftValue ) - static_cast< INT >( RightValue );
        }
    }

    return 0;
}

template< typename CharType >
struct CharacterSet
{
    ULONG64         Bits[ 4 ];
    const CharType* Wide;
};

template< typename CharType >
static VOID
BuildSet(
    _Out_ CharacterSet< CharType >& Set,
    _In_z_ const CharType* Control,
    _In_ bool IncludeEnd
    )
{
    Set.Bits[ 0 ] = IncludeEnd ? 1 : 0;
    Set.Bits[ 1 ] = 0;
    Set.Bits[ 2 ] = 0;
    Set.Bits[ 3 ] = 0;
    Set.Wide      = nullptr;

    for ( const CharType* Cursor = Control; *Cursor != 0; Cursor++ )
    {
        const ULONG Value = static_cast< ULONG >( static_cast< MakeUnsignedCharacter< CharType > >( *Cursor ) );

        if ( Value < 256 )
        {
            Set.Bits[ Value >> 6 ] |= 1ULL << ( Value & 63 );
        }
        else
        {
            Set.Wide = Control;
        }
    }
}

template< typename CharType >
static bool
Contains(
    _In_ const CharacterSet< CharType >& Set,
    _In_ CharType Character
    )
{
    const ULONG Value = static_cast< ULONG >( static_cast< MakeUnsignedCharacter< CharType > >( Character ) );

    if ( Value < 256 )
    {
        return ( Set.Bits[ Value >> 6 ] >> ( Value & 63 ) & 1 ) != 0;
    }

    if ( Set.Wide == nullptr )
    {
        return false;
    }

    for ( const CharType* Cursor = Set.Wide; *Cursor != 0; Cursor++ )
    {
        if ( *Cursor == Character )
        {
            return true;
        }
    }

    return false;
}

template< typename CharType >
static SIZE_T
Span(
    _In_z_ const CharType* String,
    _In_z_ const CharType* Control,
    _In_ bool Inside
    )
{
    CharacterSet< CharType > Set;

    BuildSet( Set, Control, !Inside );

    SIZE_T Index = 0;

    while ( Contains( Set, String[ Index ] ) == Inside )
    {
        Index++;
    }

    return Index;
}

template< typename CharType >
static CharType*
NextToken(
    _Inout_opt_z_ CharType* String,
    _In_opt_z_ const CharType* Delimiters,
    _Inout_opt_ CharType** Context
    )
{
    if ( Delimiters == nullptr || Context == nullptr || ( String == nullptr && *Context == nullptr ) )
    {
        Crt::SetErrno( EINVAL );
        return nullptr;
    }

    CharType* Cursor = String != nullptr ? String : *Context;

    Cursor += Span( Cursor, Delimiters, true );

    if ( *Cursor == 0 )
    {
        *Context = Cursor;
        return nullptr;
    }

    CharType* const Token = Cursor;

    Cursor += Span( Cursor, Delimiters, false );

    if ( *Cursor != 0 )
    {
        *Cursor++ = 0;
    }

    *Context = Cursor;

    return Token;
}

template< typename CharType >
static CharType*
Duplicate(
    _In_opt_z_ const CharType* String
    )
{
    if ( String == nullptr )
    {
        return nullptr;
    }

    const SIZE_T    Count = StringLength( String ) + 1;
    CharType* const Copy  = static_cast< CharType* >( malloc( Count * sizeof( CharType ) ) );

    if ( Copy == nullptr )
    {
        Crt::SetErrno( ENOMEM );
        return nullptr;
    }

    CopyCharacters( Copy, String, Count );

    return Copy;
}

#if defined( CRT_USER_MODE )
static thread_local CHAR*  NarrowTokenContext;
static thread_local WCHAR* WideTokenContext;
#endif

extern "C"
{
    CRT_NO_BUILTIN
    CHAR*
    __cdecl
    strcpy(
        _Out_writes_z_( _String_length_( Source ) + 1 ) PSTR Destination,
        _In_z_ PCSTR Source
        )
    {
        return CopyString( Destination, Source );
    }

    CRT_NO_BUILTIN
    WCHAR*
    __cdecl
    wcscpy(
        _Out_writes_z_( _String_length_( Source ) + 1 ) PWSTR Destination,
        _In_z_ PCWSTR Source
        )
    {
        return CopyString( Destination, Source );
    }

    CRT_NO_BUILTIN
    CHAR*
    __cdecl
    strncpy(
        _Out_writes_( Count ) PSTR Destination,
        _In_reads_or_z_( Count ) PCSTR Source,
        _In_ size_t Count
        )
    {
        return CopyBounded( Destination, Source, Count );
    }

    CRT_NO_BUILTIN
    WCHAR*
    __cdecl
    wcsncpy(
        _Out_writes_( Count ) PWSTR Destination,
        _In_reads_or_z_( Count ) PCWSTR Source,
        _In_ size_t Count
        )
    {
        return CopyBounded( Destination, Source, Count );
    }

    CRT_NO_BUILTIN
    CHAR*
    __cdecl
    strcat(
        _Inout_z_ PSTR Destination,
        _In_z_ PCSTR Source
        )
    {
        CopyString( Destination + StringLength( Destination ), Source );

        return Destination;
    }

    CRT_NO_BUILTIN
    WCHAR*
    __cdecl
    wcscat(
        _Inout_z_ PWSTR Destination,
        _In_z_ PCWSTR Source
        )
    {
        CopyString( Destination + StringLength( Destination ), Source );

        return Destination;
    }

    CRT_NO_BUILTIN
    CHAR*
    __cdecl
    strncat(
        _Inout_z_ PSTR Destination,
        _In_reads_or_z_( Count ) PCSTR Source,
        _In_ size_t Count
        )
    {
        return AppendBounded( Destination, Source, Count );
    }

    CRT_NO_BUILTIN
    WCHAR*
    __cdecl
    wcsncat(
        _Inout_z_ PWSTR Destination,
        _In_reads_or_z_( Count ) PCWSTR Source,
        _In_ size_t Count
        )
    {
        return AppendBounded( Destination, Source, Count );
    }

    INT
    __cdecl
    strcpy_s(
        _Out_writes_z_( Size ) PSTR Destination,
        _In_ size_t Size,
        _In_z_ PCSTR Source
        )
    {
        return CopyChecked( Destination, Size, Source );
    }

    INT
    __cdecl
    wcscpy_s(
        _Out_writes_z_( Size ) PWSTR Destination,
        _In_ size_t Size,
        _In_z_ PCWSTR Source
        )
    {
        return CopyChecked( Destination, Size, Source );
    }

    INT
    __cdecl
    strcat_s(
        _Inout_updates_z_( Size ) PSTR Destination,
        _In_ size_t Size,
        _In_z_ PCSTR Source
        )
    {
        return AppendChecked( Destination, Size, Source, Crt::Truncate, true );
    }

    INT
    __cdecl
    wcscat_s(
        _Inout_updates_z_( Size ) PWSTR Destination,
        _In_ size_t Size,
        _In_z_ PCWSTR Source
        )
    {
        return AppendChecked( Destination, Size, Source, Crt::Truncate, true );
    }

    INT
    __cdecl
    strncpy_s(
        _Out_writes_z_( Size ) PSTR Destination,
        _In_ size_t Size,
        _In_reads_or_z_( Count ) PCSTR Source,
        _In_ size_t Count
        )
    {
        return CopyCountChecked( Destination, Size, Source, Count );
    }

    INT
    __cdecl
    wcsncpy_s(
        _Out_writes_z_( Size ) PWSTR Destination,
        _In_ size_t Size,
        _In_reads_or_z_( Count ) PCWSTR Source,
        _In_ size_t Count
        )
    {
        return CopyCountChecked( Destination, Size, Source, Count );
    }

    INT
    __cdecl
    strncat_s(
        _Inout_updates_z_( Size ) PSTR Destination,
        _In_ size_t Size,
        _In_reads_or_z_( Count ) PCSTR Source,
        _In_ size_t Count
        )
    {
        return AppendChecked( Destination, Size, Source, Count );
    }

    INT
    __cdecl
    wcsncat_s(
        _Inout_updates_z_( Size ) PWSTR Destination,
        _In_ size_t Size,
        _In_reads_or_z_( Count ) PCWSTR Source,
        _In_ size_t Count
        )
    {
        return AppendChecked( Destination, Size, Source, Count );
    }

    INT
    __cdecl
    _stricmp(
        _In_z_ PCSTR Left,
        _In_z_ PCSTR Right
        )
    {
        return CompareIgnoringCase( Left, Right, static_cast< SIZE_T >( -1 ) );
    }

    INT
    __cdecl
    _strnicmp(
        _In_reads_or_z_( Count ) PCSTR Left,
        _In_reads_or_z_( Count ) PCSTR Right,
        _In_ size_t Count
        )
    {
        return CompareIgnoringCase( Left, Right, Count );
    }

    INT
    __cdecl
    _wcsicmp(
        _In_z_ PCWSTR Left,
        _In_z_ PCWSTR Right
        )
    {
        return CompareIgnoringCase( Left, Right, static_cast< SIZE_T >( -1 ) );
    }

    INT
    __cdecl
    _wcsnicmp(
        _In_reads_or_z_( Count ) PCWSTR Left,
        _In_reads_or_z_( Count ) PCWSTR Right,
        _In_ size_t Count
        )
    {
        return CompareIgnoringCase( Left, Right, Count );
    }

    size_t
    __cdecl
    strspn(
        _In_z_ PCSTR String,
        _In_z_ PCSTR Control
        )
    {
        return Span( String, Control, true );
    }

    size_t
    __cdecl
    wcsspn(
        _In_z_ PCWSTR String,
        _In_z_ PCWSTR Control
        )
    {
        return Span( String, Control, true );
    }

    size_t
    __cdecl
    strcspn(
        _In_z_ PCSTR String,
        _In_z_ PCSTR Control
        )
    {
        return Span( String, Control, false );
    }

    size_t
    __cdecl
    wcscspn(
        _In_z_ PCWSTR String,
        _In_z_ PCWSTR Control
        )
    {
        return Span( String, Control, false );
    }

    _CONST_RETURN CHAR*
    __cdecl
    strpbrk(
        _In_z_ PCSTR String,
        _In_z_ PCSTR Control
        )
    {
        const PCSTR Found = String + Span( String, Control, false );

        return *Found != '\0' ? const_cast< CHAR* >( Found ) : nullptr;
    }

    _CONST_RETURN WCHAR*
    __cdecl
    wcspbrk(
        _In_z_ PCWSTR String,
        _In_z_ PCWSTR Control
        )
    {
        const PCWSTR Found = String + Span( String, Control, false );

        return *Found != L'\0' ? const_cast< WCHAR* >( Found ) : nullptr;
    }

    CHAR*
    __cdecl
    strtok_s(
        _Inout_opt_z_ PSTR String,
        _In_z_ PCSTR Delimiters,
        _Inout_ CHAR** Context
        )
    {
        return NextToken( String, Delimiters, Context );
    }

    WCHAR*
    __cdecl
    wcstok_s(
        _Inout_opt_z_ PWSTR String,
        _In_z_ PCWSTR Delimiters,
        _Inout_ WCHAR** Context
        )
    {
        return NextToken( String, Delimiters, Context );
    }

    CHAR*
    __cdecl
    strtok_r(
        _Inout_opt_z_ PSTR String,
        _In_z_ PCSTR Delimiters,
        _Inout_ CHAR** Context
        )
    {
        return NextToken( String, Delimiters, Context );
    }

#if defined( CRT_USER_MODE )
    CHAR*
    __cdecl
    strtok(
        _Inout_opt_z_ PSTR String,
        _In_z_ PCSTR Delimiters
        )
    {
        if ( String == nullptr && NarrowTokenContext == nullptr )
        {
            return nullptr;
        }

        return NextToken( String, Delimiters, &NarrowTokenContext );
    }

    WCHAR*
    __cdecl
    wcstok(
        _Inout_opt_z_ PWSTR String,
        _In_z_ PCWSTR Delimiters,
        _Inout_opt_ WCHAR** Context
        )
    {
        if ( Context == nullptr )
        {
            if ( String == nullptr && WideTokenContext == nullptr )
            {
                return nullptr;
            }

            Context = &WideTokenContext;
        }

        return NextToken( String, Delimiters, Context );
    }

#if defined( CRT_ABI_GNU )
    WCHAR*
    __cdecl
    _wcstok(
        _Inout_opt_z_ PWSTR String,
        _In_z_ PCWSTR Delimiters
        )
    {
        return wcstok( String, Delimiters, nullptr );
    }
#endif
#endif

    CHAR*
    __cdecl
    _strdup(
        _In_opt_z_ PCSTR String
        )
    {
        return Duplicate( String );
    }

    WCHAR*
    __cdecl
    _wcsdup(
        _In_opt_z_ PCWSTR String
        )
    {
        return Duplicate( String );
    }

    CHAR*
    __cdecl
    strdup(
        _In_opt_z_ PCSTR String
        )
    {
        return Duplicate( String );
    }

    WCHAR*
    __cdecl
    wcsdup(
        _In_opt_z_ PCWSTR String
        )
    {
        return Duplicate( String );
    }
}

CRT_IMPORT_POINTER_OF( strcpy_s, INT ( __cdecl* )( PSTR, size_t, PCSTR ) );
CRT_IMPORT_POINTER_OF( wcscpy_s, INT ( __cdecl* )( PWSTR, size_t, PCWSTR ) );
CRT_IMPORT_POINTER_OF( strcat_s, INT ( __cdecl* )( PSTR, size_t, PCSTR ) );
CRT_IMPORT_POINTER_OF( wcscat_s, INT ( __cdecl* )( PWSTR, size_t, PCWSTR ) );
CRT_IMPORT_POINTER_OF( strncpy_s, INT ( __cdecl* )( PSTR, size_t, PCSTR, size_t ) );
CRT_IMPORT_POINTER_OF( wcsncpy_s, INT ( __cdecl* )( PWSTR, size_t, PCWSTR, size_t ) );
CRT_IMPORT_POINTER_OF( strncat_s, INT ( __cdecl* )( PSTR, size_t, PCSTR, size_t ) );
CRT_IMPORT_POINTER_OF( wcsncat_s, INT ( __cdecl* )( PWSTR, size_t, PCWSTR, size_t ) );
CRT_IMPORT_POINTER( _stricmp );
CRT_IMPORT_POINTER( _strnicmp );
CRT_IMPORT_POINTER( _wcsicmp );
CRT_IMPORT_POINTER( _wcsnicmp );
CRT_IMPORT_POINTER( strtok_s );
CRT_IMPORT_POINTER( wcstok_s );

#if defined( CRT_USER_MODE )
CRT_IMPORT_POINTER( strtok );
CRT_IMPORT_POINTER_OF( wcstok, WCHAR* ( __cdecl* )( PWSTR, PCWSTR, WCHAR** ) );
CRT_IMPORT_POINTER( _wcstok );
#endif

CRT_IMPORT_POINTER( _strdup );
CRT_IMPORT_POINTER( _wcsdup );
