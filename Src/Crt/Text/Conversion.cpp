#include "Crt/Text/Conversion.h"
#include "Crt/Core/Errno.h"
#include "Crt/Text/Number.h"

#if defined( __USE_MINGW_STRTOX )
#define CRT_NARROW_NAME( Name, MingwName ) MingwName
#else
#define CRT_NARROW_NAME( Name, MingwName ) Name
#endif

#if defined( __USE_MINGW_STRTOX ) && !defined( _UCRT )
#define CRT_WIDE_NAME( Name, MingwName ) MingwName
#else
#define CRT_WIDE_NAME( Name, MingwName ) Name
#endif

static constexpr SIZE_T Unbounded = static_cast< SIZE_T >( -1 ) / 4;

template< typename CharType >
static const CharType*
SkipSpace(
    _In_z_ const CharType* String
    )
{
    while ( *String == ' ' || ( *String >= '\t' && *String <= '\r' ) )
    {
        String++;
    }

    return String;
}

template< typename Type, typename CharType >
static Type
TextToFloat(
    _In_z_ const CharType* String,
    _Out_opt_ CharType** End
    )
{
    const CharType* Cursor     = SkipSpace( String );
    Type            Value      = 0;
    bool            OutOfRange = false;
    SIZE_T          Used       = 0;

    if constexpr ( sizeof( Type ) == sizeof( double ) )
    {
        Used = Crt::ParseDouble( Cursor, Unbounded, Value, OutOfRange );
    }
    else
    {
        Used = Crt::ParseFloat( Cursor, Unbounded, Value, OutOfRange );
    }

    if ( End != nullptr )
    {
        *End = const_cast< CharType* >( Used == 0 ? String : Cursor + Used );
    }

    if ( Used != 0 && OutOfRange )
    {
        Crt::SetErrno( ERANGE );
    }

    return Used == 0 ? Type( 0 ) : Value;
}

template< typename Type, typename CharType >
static Type
TextToInteger(
    _In_z_ const CharType* String,
    _Out_opt_ CharType** End,
    _In_ INT Base
    )
{
    constexpr bool    Signed  = static_cast< Type >( -1 ) < 0;
    constexpr ULONG64 Maximum = ~0ULL >> ( 64 - sizeof( Type ) * 8 + ( Signed ? 1 : 0 ) );

    const CharType* Cursor    = SkipSpace( String );
    ULONG64         Magnitude = 0;
    bool            Negative  = false;
    bool            Overflow  = false;
    SIZE_T          Used      = 0;

    if ( Base >= 0 && Base <= 36 && Base != 1 )
    {
        Used = Crt::ParseInteger( Cursor, Unbounded, static_cast< ULONG >( Base ), Magnitude, Negative, Overflow );
    }
    else
    {
        Crt::SetErrno( EINVAL );
    }

    if ( End != nullptr )
    {
        *End = const_cast< CharType* >( Used == 0 ? String : Cursor + Used );
    }

    if ( Used == 0 )
    {
        return 0;
    }

    if constexpr ( Signed )
    {
        if ( Overflow || Magnitude > Maximum + ( Negative ? 1 : 0 ) )
        {
            Crt::SetErrno( ERANGE );

            return Negative ? static_cast< Type >( ~Maximum ) : static_cast< Type >( Maximum );
        }

        return Negative ? static_cast< Type >( 0 - Magnitude ) : static_cast< Type >( Magnitude );
    }
    else
    {
        if ( Overflow || Magnitude > Maximum )
        {
            Crt::SetErrno( ERANGE );

            return static_cast< Type >( Maximum );
        }

        return static_cast< Type >( Negative ? 0 - Magnitude : Magnitude );
    }
}

double
__cdecl
CRT_NARROW_NAME( strtod, __mingw_strtod )(
    _In_z_ PCSTR String,
    _Out_opt_ PSTR* End
    )
{
    return TextToFloat< double >( String, End );
}

float
__cdecl
CRT_NARROW_NAME( strtof, __mingw_strtof )(
    _In_z_ PCSTR String,
    _Out_opt_ PSTR* End
    )
{
    return TextToFloat< float >( String, End );
}

double
__cdecl
atof(
    _In_z_ PCSTR String
    )
{
    return TextToFloat< double, CHAR >( String, nullptr );
}

double
__cdecl
CRT_WIDE_NAME( wcstod, __mingw_wcstod )(
    _In_z_ PCWSTR String,
    _Out_opt_ PWSTR* End
    )
{
    return TextToFloat< double >( String, End );
}

float
__cdecl
CRT_WIDE_NAME( wcstof, __mingw_wcstof )(
    _In_z_ PCWSTR String,
    _Out_opt_ PWSTR* End
    )
{
    return TextToFloat< float >( String, End );
}

#if defined( CRT_ABI_MSVC )
double
__cdecl
_wtof(
    _In_z_ PCWSTR String
    )
{
    return TextToFloat< double, WCHAR >( String, nullptr );
}
#endif

LONG
__cdecl
strtol(
    _In_z_ PCSTR String,
    _Out_opt_ PSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< LONG >( String, End, Base );
}

ULONG
__cdecl
strtoul(
    _In_z_ PCSTR String,
    _Out_opt_ PSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< ULONG >( String, End, Base );
}

LONG64
__cdecl
strtoll(
    _In_z_ PCSTR String,
    _Out_opt_ PSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< LONG64 >( String, End, Base );
}

ULONG64
__cdecl
strtoull(
    _In_z_ PCSTR String,
    _Out_opt_ PSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< ULONG64 >( String, End, Base );
}

#if defined( CRT_ABI_MSVC )
LONG64
__cdecl
_strtoi64(
    _In_z_ PCSTR String,
    _Out_opt_ PSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< LONG64 >( String, End, Base );
}

ULONG64
__cdecl
_strtoui64(
    _In_z_ PCSTR String,
    _Out_opt_ PSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< ULONG64 >( String, End, Base );
}
#endif

LONG
__cdecl
wcstol(
    _In_z_ PCWSTR String,
    _Out_opt_ PWSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< LONG >( String, End, Base );
}

ULONG
__cdecl
wcstoul(
    _In_z_ PCWSTR String,
    _Out_opt_ PWSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< ULONG >( String, End, Base );
}

LONG64
__cdecl
wcstoll(
    _In_z_ PCWSTR String,
    _Out_opt_ PWSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< LONG64 >( String, End, Base );
}

ULONG64
__cdecl
wcstoull(
    _In_z_ PCWSTR String,
    _Out_opt_ PWSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< ULONG64 >( String, End, Base );
}

#if defined( CRT_ABI_MSVC )
LONG64
__cdecl
_wcstoi64(
    _In_z_ PCWSTR String,
    _Out_opt_ PWSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< LONG64 >( String, End, Base );
}

ULONG64
__cdecl
_wcstoui64(
    _In_z_ PCWSTR String,
    _Out_opt_ PWSTR* End,
    _In_ INT Base
    )
{
    return TextToInteger< ULONG64 >( String, End, Base );
}
#endif

INT
__cdecl
atoi(
    _In_z_ PCSTR String
    )
{
    return static_cast< INT >( TextToInteger< LONG, CHAR >( String, nullptr, 10 ) );
}

LONG
__cdecl
atol(
    _In_z_ PCSTR String
    )
{
    return TextToInteger< LONG, CHAR >( String, nullptr, 10 );
}

LONG64
__cdecl
atoll(
    _In_z_ PCSTR String
    )
{
    return TextToInteger< LONG64, CHAR >( String, nullptr, 10 );
}

#if defined( CRT_ABI_MSVC )
LONG64
__cdecl
_atoi64(
    _In_z_ PCSTR String
    )
{
    return TextToInteger< LONG64, CHAR >( String, nullptr, 10 );
}

INT
__cdecl
_wtoi(
    _In_z_ PCWSTR String
    )
{
    return static_cast< INT >( TextToInteger< LONG, WCHAR >( String, nullptr, 10 ) );
}

LONG
__cdecl
_wtol(
    _In_z_ PCWSTR String
    )
{
    return TextToInteger< LONG, WCHAR >( String, nullptr, 10 );
}

LONG64
__cdecl
_wtoll(
    _In_z_ PCWSTR String
    )
{
    return TextToInteger< LONG64, WCHAR >( String, nullptr, 10 );
}

LONG64
__cdecl
_wtoi64(
    _In_z_ PCWSTR String
    )
{
    return TextToInteger< LONG64, WCHAR >( String, nullptr, 10 );
}
#endif
