#include "Crt/Core/Errno.h"
#include "Crt/Math/Math.h"

static bool
IsNotNumber(
    _In_ double Value
    )
{
    return Value != Value;
}

static bool
IsFiniteValue(
    _In_ double Value
    )
{
    return Value - Value == 0.0;
}

static double
Checked(
    _In_ double Result,
    _In_ double First,
    _In_ double Second = 0.0
    )
{
    if ( IsNotNumber( Result ) )
    {
        if ( !IsNotNumber( First ) && !IsNotNumber( Second ) )
        {
            Crt::SetErrno( EDOM );
        }
    }
    else if ( !IsFiniteValue( Result ) && IsFiniteValue( First ) && IsFiniteValue( Second ) )
    {
        Crt::SetErrno( ERANGE );
    }

    return Result;
}

static float
Checked(
    _In_ float Result,
    _In_ float First,
    _In_ float Second = 0.0f
    )
{
    return static_cast< float >(
        Checked( static_cast< double >( Result ), static_cast< double >( First ), static_cast< double >( Second ) )
    );
}

#if defined( CRT_COMPILER_MSVC )
extern "C"
{
    double
    __cdecl
    acos(
        _In_ double Value
        );

    double
    __cdecl
    asin(
        _In_ double Value
        );

    double
    __cdecl
    atan(
        _In_ double Value
        );

    double
    __cdecl
    ceil(
        _In_ double Value
        );

    double
    __cdecl
    cos(
        _In_ double Value
        );

    double
    __cdecl
    cosh(
        _In_ double Value
        );

    double
    __cdecl
    exp(
        _In_ double Value
        );

    double
    __cdecl
    fabs(
        _In_ double Value
        );

    double
    __cdecl
    floor(
        _In_ double Value
        );

    double
    __cdecl
    log(
        _In_ double Value
        );

    double
    __cdecl
    log10(
        _In_ double Value
        );

    double
    __cdecl
    sin(
        _In_ double Value
        );

    double
    __cdecl
    sinh(
        _In_ double Value
        );

    double
    __cdecl
    sqrt(
        _In_ double Value
        );

    double
    __cdecl
    tan(
        _In_ double Value
        );

    double
    __cdecl
    tanh(
        _In_ double Value
        );

    double
    __cdecl
    atan2(
        _In_ double Y,
        _In_ double X
        );

    double
    __cdecl
    fmod(
        _In_ double Left,
        _In_ double Right
        );

    double
    __cdecl
    pow(
        _In_ double Base,
        _In_ double Exponent
        );
}

#pragma function( \
    acos,         \
    asin,         \
    atan,         \
    atan2,        \
    ceil,         \
    cos,          \
    cosh,         \
    exp,          \
    fabs,         \
    floor,        \
    fmod,         \
    log,          \
    log10,        \
    pow,          \
    sin,          \
    sinh,         \
    sqrt,         \
    tan,          \
    tanh          \
)

#if defined( CRT_ARCH_X64 )
extern "C"
{
    float __cdecl
    acosf( _In_ float Value );

    float __cdecl
    asinf( _In_ float Value );

    float __cdecl
    atanf( _In_ float Value );

    float __cdecl
    ceilf( _In_ float Value );

    float __cdecl
    cosf( _In_ float Value );

    float __cdecl
    coshf( _In_ float Value );

    float __cdecl
    expf( _In_ float Value );

    float __cdecl
    floorf( _In_ float Value );

    float __cdecl
    logf( _In_ float Value );

    float __cdecl
    log10f( _In_ float Value );

    float __cdecl
    log2f( _In_ float Value );

    float __cdecl
    sinf( _In_ float Value );

    float __cdecl
    sinhf( _In_ float Value );

    float __cdecl
    sqrtf( _In_ float Value );

    float __cdecl
    tanf( _In_ float Value );

    float __cdecl
    tanhf( _In_ float Value );

    double __cdecl
    log2( _In_ double Value );

    float __cdecl
    atan2f( _In_ float Y, _In_ float X );

    float __cdecl
    fmodf( _In_ float Left, _In_ float Right );

    float __cdecl
    powf( _In_ float Base, _In_ float Exponent );
}

#pragma function( acosf, asinf, atanf, atan2f, ceilf, cosf, coshf, expf, floorf, fmodf, log2, log2f, logf )
#pragma function( log10f, powf, sinf, sinhf, sqrtf, tanf, tanhf )
#endif
#endif

static float
NextAfterFloat(
    _In_ float From,
    _In_ float Toward
    )
{
    if ( From != From || Toward != Toward )
    {
        return From + Toward;
    }

    if ( From == Toward )
    {
        return Toward;
    }

    const ULONG Bits = __builtin_bit_cast( ULONG, From );

    if ( ( Bits << 1 ) == 0 )
    {
        return __builtin_bit_cast( float, ( __builtin_bit_cast( ULONG, Toward ) & 0x80000000UL ) | 1 );
    }

    const bool Up = ( From < Toward ) == ( ( Bits & 0x80000000UL ) == 0 );

    return __builtin_bit_cast( float, Up ? Bits + 1 : Bits - 1 );
}

extern "C"
{
    double
    __cdecl
    sqrt(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Sqrt( Value ), Value );
    }

    float
    __cdecl
    sqrtf(
        _In_ float Value
        )
    {
        return Checked( CrtSquareRootFloat( Value ), Value );
    }

    double
    __cdecl
    cbrt(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Cbrt( Value ), Value );
    }

    float
    __cdecl
    cbrtf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Cbrt( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    exp(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Exp( Value ), Value );
    }

    float
    __cdecl
    expf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Exp( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    exp2(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Exp2( Value ), Value );
    }

    float
    __cdecl
    exp2f(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Exp2( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    expm1(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Expm1( Value ), Value );
    }

    float
    __cdecl
    expm1f(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Expm1( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    log(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Log( Value ), Value );
    }

    float
    __cdecl
    logf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Log( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    log2(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Log2( Value ), Value );
    }

    float
    __cdecl
    log2f(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Log2( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    log10(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Log10( Value ), Value );
    }

    float
    __cdecl
    log10f(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Log10( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    log1p(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Log1p( Value ), Value );
    }

    float
    __cdecl
    log1pf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Log1p( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    sin(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Sin( Value ), Value );
    }

    float
    __cdecl
    sinf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Sin( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    cos(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Cos( Value ), Value );
    }

    float
    __cdecl
    cosf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Cos( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    tan(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Tan( Value ), Value );
    }

    float
    __cdecl
    tanf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Tan( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    asin(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Asin( Value ), Value );
    }

    float
    __cdecl
    asinf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Asin( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    acos(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Acos( Value ), Value );
    }

    float
    __cdecl
    acosf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Acos( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    atan(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Atan( Value ), Value );
    }

    float
    __cdecl
    atanf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Atan( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    sinh(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Sinh( Value ), Value );
    }

    float
    __cdecl
    sinhf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Sinh( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    cosh(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Cosh( Value ), Value );
    }

    float
    __cdecl
    coshf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Cosh( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    tanh(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Tanh( Value ), Value );
    }

    float
    __cdecl
    tanhf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Tanh( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    asinh(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Asinh( Value ), Value );
    }

    float
    __cdecl
    asinhf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Asinh( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    acosh(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Acosh( Value ), Value );
    }

    float
    __cdecl
    acoshf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Acosh( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    atanh(
        _In_ double Value
        )
    {
        return Checked( Crt::Math::Atanh( Value ), Value );
    }

    float
    __cdecl
    atanhf(
        _In_ float Value
        )
    {
        return Checked( static_cast< float >( Crt::Math::Atanh( static_cast< double >( Value ) ) ), Value );
    }

    double
    __cdecl
    floor(
        _In_ double Value
        )
    {
        return Crt::Math::Floor( Value );
    }

    float
    __cdecl
    floorf(
        _In_ float Value
        )
    {
        return static_cast< float >( Crt::Math::Floor( static_cast< double >( Value ) ) );
    }

    double
    __cdecl
    ceil(
        _In_ double Value
        )
    {
        return Crt::Math::Ceil( Value );
    }

    float
    __cdecl
    ceilf(
        _In_ float Value
        )
    {
        return static_cast< float >( Crt::Math::Ceil( static_cast< double >( Value ) ) );
    }

    double
    __cdecl
    trunc(
        _In_ double Value
        )
    {
        return Crt::Math::Trunc( Value );
    }

    float
    __cdecl
    truncf(
        _In_ float Value
        )
    {
        return static_cast< float >( Crt::Math::Trunc( static_cast< double >( Value ) ) );
    }

    double
    __cdecl
    round(
        _In_ double Value
        )
    {
        return Crt::Math::Round( Value );
    }

    float
    __cdecl
    roundf(
        _In_ float Value
        )
    {
        return static_cast< float >( Crt::Math::Round( static_cast< double >( Value ) ) );
    }

    double
    __cdecl
    rint(
        _In_ double Value
        )
    {
        return Crt::Math::Rint( Value );
    }

    float
    __cdecl
    rintf(
        _In_ float Value
        )
    {
        return static_cast< float >( Crt::Math::Rint( static_cast< double >( Value ) ) );
    }

    double
    __cdecl
    fabs(
        _In_ double Value
        )
    {
        return Crt::Math::Fabs( Value );
    }

    float
    __cdecl
    fabsf(
        _In_ float Value
        )
    {
        return static_cast< float >( Crt::Math::Fabs( static_cast< double >( Value ) ) );
    }

    double
    __cdecl
    nearbyint(
        _In_ double Value
        )
    {
        return Crt::Math::Rint( Value );
    }

    float
    __cdecl
    nearbyintf(
        _In_ float Value
        )
    {
        return static_cast< float >( Crt::Math::Rint( static_cast< double >( Value ) ) );
    }

    double
    __cdecl
    pow(
        _In_ double Base,
        _In_ double Exponent
        )
    {
        return Checked( Crt::Math::Pow( Base, Exponent ), Base, Exponent );
    }

    float
    __cdecl
    powf(
        _In_ float Base,
        _In_ float Exponent
        )
    {
        return Checked(
            static_cast< float >( Crt::Math::Pow( static_cast< double >( Base ), static_cast< double >( Exponent ) ) ),
            Base,
            Exponent
        );
    }

    double
    __cdecl
    atan2(
        _In_ double Y,
        _In_ double X
        )
    {
        return Checked( Crt::Math::Atan2( Y, X ), Y, X );
    }

    float
    __cdecl
    atan2f(
        _In_ float Y,
        _In_ float X
        )
    {
        return Checked(
            static_cast< float >( Crt::Math::Atan2( static_cast< double >( Y ), static_cast< double >( X ) ) ),
            Y,
            X
        );
    }

    double
    __cdecl
    hypot(
        _In_ double Left,
        _In_ double Right
        )
    {
        return Checked( Crt::Math::Hypot( Left, Right ), Left, Right );
    }

    float
    __cdecl
    hypotf(
        _In_ float Left,
        _In_ float Right
        )
    {
        return Checked(
            static_cast< float >( Crt::Math::Hypot( static_cast< double >( Left ), static_cast< double >( Right ) ) ),
            Left,
            Right
        );
    }

    double
    __cdecl
    fmod(
        _In_ double Left,
        _In_ double Right
        )
    {
        return Checked( Crt::Math::Fmod( Left, Right ), Left, Right );
    }

    float
    __cdecl
    fmodf(
        _In_ float Left,
        _In_ float Right
        )
    {
        return Checked(
            static_cast< float >( Crt::Math::Fmod( static_cast< double >( Left ), static_cast< double >( Right ) ) ),
            Left,
            Right
        );
    }

    double
    __cdecl
    copysign(
        _In_ double Magnitude,
        _In_ double Sign
        )
    {
        return Crt::Math::Copysign( Magnitude, Sign );
    }

    float
    __cdecl
    copysignf(
        _In_ float Magnitude,
        _In_ float Sign
        )
    {
        return static_cast< float >(
            Crt::Math::Copysign( static_cast< double >( Magnitude ), static_cast< double >( Sign ) )
        );
    }

    double
    __cdecl
    fmin(
        _In_ double Left,
        _In_ double Right
        )
    {
        return Crt::Math::Fmin( Left, Right );
    }

    float
    __cdecl
    fminf(
        _In_ float Left,
        _In_ float Right
        )
    {
        return static_cast< float >( Crt::Math::Fmin( static_cast< double >( Left ), static_cast< double >( Right ) ) );
    }

    double
    __cdecl
    fmax(
        _In_ double Left,
        _In_ double Right
        )
    {
        return Crt::Math::Fmax( Left, Right );
    }

    float
    __cdecl
    fmaxf(
        _In_ float Left,
        _In_ float Right
        )
    {
        return static_cast< float >( Crt::Math::Fmax( static_cast< double >( Left ), static_cast< double >( Right ) ) );
    }

    double
    __cdecl
    fdim(
        _In_ double Left,
        _In_ double Right
        )
    {
        return Checked( Crt::Math::Fdim( Left, Right ), Left, Right );
    }

    float
    __cdecl
    fdimf(
        _In_ float Left,
        _In_ float Right
        )
    {
        return Checked(
            static_cast< float >( Crt::Math::Fdim( static_cast< double >( Left ), static_cast< double >( Right ) ) ),
            Left,
            Right
        );
    }

    double
    __cdecl
    nextafter(
        _In_ double From,
        _In_ double Toward
        )
    {
        return Checked( Crt::Math::NextAfter( From, Toward ), From, Toward );
    }

    float
    __cdecl
    nextafterf(
        _In_ float From,
        _In_ float Toward
        )
    {
        return Checked( NextAfterFloat( From, Toward ), From, Toward );
    }

    double
    __cdecl
    _copysign(
        _In_ double Magnitude,
        _In_ double Sign
        )
    {
        return Crt::Math::Copysign( Magnitude, Sign );
    }

    double
    __cdecl
    ldexp(
        _In_ double Value,
        _In_ INT Exponent
        )
    {
        return Checked( Crt::Math::Ldexp( Value, Exponent ), Value );
    }

    float
    __cdecl
    ldexpf(
        _In_ float Value,
        _In_ INT Exponent
        )
    {
        return Checked( static_cast< float >( Crt::Math::Ldexp( static_cast< double >( Value ), Exponent ) ), Value );
    }

    double
    __cdecl
    scalbn(
        _In_ double Value,
        _In_ INT Exponent
        )
    {
        return Checked( Crt::Math::Ldexp( Value, Exponent ), Value );
    }

    float
    __cdecl
    scalbnf(
        _In_ float Value,
        _In_ INT Exponent
        )
    {
        return Checked( static_cast< float >( Crt::Math::Ldexp( static_cast< double >( Value ), Exponent ) ), Value );
    }

    double
    __cdecl
    frexp(
        _In_ double Value,
        _Out_ INT* Exponent
        )
    {
        return Crt::Math::Frexp( Value, Exponent );
    }

    float
    __cdecl
    frexpf(
        _In_ float Value,
        _Out_ INT* Exponent
        )
    {
        return static_cast< float >( Crt::Math::Frexp( static_cast< double >( Value ), Exponent ) );
    }

    double
    __cdecl
    modf(
        _In_ double Value,
        _Out_ double* Integer
        )
    {
        return Crt::Math::Modf( Value, Integer );
    }

    LONG64
    __cdecl
    llround(
        _In_ double Value
        )
    {
        return Crt::Math::LlRound( Value );
    }

    LONG64
    __cdecl
    llroundf(
        _In_ float Value
        )
    {
        return Crt::Math::LlRound( static_cast< double >( Value ) );
    }

    LONG64
    __cdecl
    llrint(
        _In_ double Value
        )
    {
        return Crt::Math::LlRint( Value );
    }

    LONG64
    __cdecl
    llrintf(
        _In_ float Value
        )
    {
        return Crt::Math::LlRint( static_cast< double >( Value ) );
    }

    float
    __cdecl
    modff(
        _In_ float Value,
        _Out_ float* Integer
        )
    {
        double       Whole    = 0.0;
        const double Fraction = Crt::Math::Modf( static_cast< double >( Value ), &Whole );

        *Integer = static_cast< float >( Whole );

        return static_cast< float >( Fraction );
    }
}

#if defined( CRT_ABI_MSVC )
extern "C"
{
    SHORT
    __cdecl
    _dclass(
        _In_ double Value
        );

    SHORT
    __cdecl
    _ldclass(
        _In_ long double Value
        );

    SHORT
    __cdecl
    _fdclass(
        _In_ float Value
        );

    SHORT
    __cdecl
    _dtest(
        _In_ double* Value
        );

    SHORT
    __cdecl
    _ldtest(
        _In_ long double* Value
        );

    SHORT
    __cdecl
    _fdtest(
        _In_ float* Value
        );
}

#if defined( CRT_COMPILER_MSVC )
#pragma function( _dclass, _ldclass, _fdclass, _dtest, _ldtest, _fdtest )
#endif

static SHORT
Classify(
    _In_ ULONG64 Bits
    )
{
    const ULONG64 Magnitude = Bits & 0x7FFFFFFFFFFFFFFFULL;

    if ( Magnitude == 0 )
    {
        return 0;
    }

    if ( Magnitude < 0x0010000000000000ULL )
    {
        return -2;
    }

    if ( Magnitude < 0x7FF0000000000000ULL )
    {
        return -1;
    }

    return Magnitude == 0x7FF0000000000000ULL ? 1 : 2;
}

static ULONG64
BitsOf(
    _In_ double Value
    )
{
    return __builtin_bit_cast( ULONG64, Value );
}

static INT
CompareOrdered(
    _In_ double Left,
    _In_ double Right
    )
{
    if ( Left < Right )
    {
        return 1;
    }

    if ( Left == Right )
    {
        return 2;
    }

    return Left > Right ? 4 : 0;
}

extern "C"
{
    SHORT
    __cdecl
    _dclass(
        _In_ double Value
        )
    {
        return Classify( BitsOf( Value ) );
    }

    SHORT
    __cdecl
    _ldclass(
        _In_ long double Value
        )
    {
        return Classify( BitsOf( static_cast< double >( Value ) ) );
    }

    SHORT
    __cdecl
    _fdclass(
        _In_ float Value
        )
    {
        return Classify( BitsOf( static_cast< double >( Value ) ) );
    }

    SHORT
    __cdecl
    _dtest(
        _In_ double* Value
        )
    {
        return Classify( BitsOf( *Value ) );
    }

    SHORT
    __cdecl
    _ldtest(
        _In_ long double* Value
        )
    {
        return Classify( BitsOf( static_cast< double >( *Value ) ) );
    }

    SHORT
    __cdecl
    _fdtest(
        _In_ float* Value
        )
    {
        return Classify( BitsOf( static_cast< double >( *Value ) ) );
    }

    INT
    __cdecl
    _dsign(
        _In_ double Value
        )
    {
        return static_cast< INT >( BitsOf( Value ) >> 63 ) * 0x8000;
    }

    INT
    __cdecl
    _ldsign(
        _In_ long double Value
        )
    {
        return static_cast< INT >( BitsOf( static_cast< double >( Value ) ) >> 63 ) * 0x8000;
    }

    INT
    __cdecl
    _fdsign(
        _In_ float Value
        )
    {
        return static_cast< INT >( __builtin_bit_cast( ULONG, Value ) >> 31 ) * 0x8000;
    }

    INT
    __cdecl
    _dpcomp(
        _In_ double Left,
        _In_ double Right
        )
    {
        return CompareOrdered( Left, Right );
    }

    INT
    __cdecl
    _ldpcomp(
        _In_ long double Left,
        _In_ long double Right
        )
    {
        return CompareOrdered( static_cast< double >( Left ), static_cast< double >( Right ) );
    }

    INT
    __cdecl
    _fdpcomp(
        _In_ float Left,
        _In_ float Right
        )
    {
        return CompareOrdered( static_cast< double >( Left ), static_cast< double >( Right ) );
    }
}
#endif
