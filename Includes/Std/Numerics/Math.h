#pragma once

#include "Crt/Math/Math.h"
#include "Std/Core/Concepts.h"
#include "Std/Numerics/Bit.h"

namespace Std::Numbers
{
    inline constexpr double E         = 0x1.5bf0a8b145769p+1;
    inline constexpr double Log2E     = 0x1.71547652b82fep+0;
    inline constexpr double Log10E    = 0x1.bcb7b1526e50ep-2;
    inline constexpr double Pi        = 0x1.921fb54442d18p+1;
    inline constexpr double InvPi     = 0x1.45f306dc9c883p-2;
    inline constexpr double InvSqrtPi = 0x1.20dd750429b6dp-1;
    inline constexpr double Ln2       = 0x1.62e42fefa39efp-1;
    inline constexpr double Ln10      = 0x1.26bb1bbb55516p+1;
    inline constexpr double Sqrt2     = 0x1.6a09e667f3bcdp+0;
    inline constexpr double Sqrt3     = 0x1.bb67ae8584caap+0;
    inline constexpr double InvSqrt3  = 0x1.279a74590331cp-1;
    inline constexpr double EGamma    = 0x1.2788cfc6fb619p-1;
    inline constexpr double Phi       = 0x1.9e3779b97f4a8p+0;
}

namespace Std
{
    [[nodiscard]]
    inline double
    Sqrt(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Sqrt( Value );
    }

    [[nodiscard]]
    inline float
    Sqrt(
        _In_ float Value
        ) noexcept
    {
        return CrtSquareRootFloat( Value );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Sqrt(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Sqrt( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Cbrt(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Cbrt( Value );
    }

    [[nodiscard]]
    inline float
    Cbrt(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Cbrt( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Cbrt(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Cbrt( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Exp(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Exp( Value );
    }

    [[nodiscard]]
    inline float
    Exp(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Exp( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Exp(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Exp( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Exp2(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Exp2( Value );
    }

    [[nodiscard]]
    inline float
    Exp2(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Exp2( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Exp2(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Exp2( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Expm1(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Expm1( Value );
    }

    [[nodiscard]]
    inline float
    Expm1(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Expm1( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Expm1(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Expm1( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Log(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Log( Value );
    }

    [[nodiscard]]
    inline float
    Log(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Log( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Log(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Log( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Log2(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Log2( Value );
    }

    [[nodiscard]]
    inline float
    Log2(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Log2( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Log2(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Log2( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Log10(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Log10( Value );
    }

    [[nodiscard]]
    inline float
    Log10(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Log10( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Log10(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Log10( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Log1p(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Log1p( Value );
    }

    [[nodiscard]]
    inline float
    Log1p(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Log1p( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Log1p(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Log1p( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Sin(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Sin( Value );
    }

    [[nodiscard]]
    inline float
    Sin(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Sin( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Sin(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Sin( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Cos(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Cos( Value );
    }

    [[nodiscard]]
    inline float
    Cos(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Cos( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Cos(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Cos( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Tan(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Tan( Value );
    }

    [[nodiscard]]
    inline float
    Tan(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Tan( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Tan(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Tan( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Asin(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Asin( Value );
    }

    [[nodiscard]]
    inline float
    Asin(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Asin( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Asin(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Asin( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Acos(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Acos( Value );
    }

    [[nodiscard]]
    inline float
    Acos(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Acos( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Acos(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Acos( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Atan(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Atan( Value );
    }

    [[nodiscard]]
    inline float
    Atan(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Atan( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Atan(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Atan( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Sinh(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Sinh( Value );
    }

    [[nodiscard]]
    inline float
    Sinh(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Sinh( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Sinh(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Sinh( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Cosh(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Cosh( Value );
    }

    [[nodiscard]]
    inline float
    Cosh(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Cosh( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Cosh(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Cosh( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Tanh(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Tanh( Value );
    }

    [[nodiscard]]
    inline float
    Tanh(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Tanh( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Tanh(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Tanh( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Asinh(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Asinh( Value );
    }

    [[nodiscard]]
    inline float
    Asinh(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Asinh( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Asinh(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Asinh( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Acosh(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Acosh( Value );
    }

    [[nodiscard]]
    inline float
    Acosh(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Acosh( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Acosh(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Acosh( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Atanh(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Atanh( Value );
    }

    [[nodiscard]]
    inline float
    Atanh(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Atanh( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Atanh(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Atanh( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Floor(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Floor( Value );
    }

    [[nodiscard]]
    inline float
    Floor(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Floor( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Floor(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Floor( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Ceil(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Ceil( Value );
    }

    [[nodiscard]]
    inline float
    Ceil(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Ceil( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Ceil(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Ceil( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Trunc(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Trunc( Value );
    }

    [[nodiscard]]
    inline float
    Trunc(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Trunc( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Trunc(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Trunc( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Round(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Round( Value );
    }

    [[nodiscard]]
    inline float
    Round(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Round( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Round(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Round( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Rint(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Rint( Value );
    }

    [[nodiscard]]
    inline float
    Rint(
        _In_ float Value
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Rint( static_cast< double >( Value ) ) );
    }

    template< Integral Type >
    [[nodiscard]]
    inline double
    Rint(
        _In_ Type Value
        ) noexcept
    {
        return Crt::Math::Rint( static_cast< double >( Value ) );
    }

    [[nodiscard]]
    inline double
    Pow(
        _In_ double Base,
        _In_ double Exponent
        ) noexcept
    {
        return Crt::Math::Pow( Base, Exponent );
    }

    [[nodiscard]]
    inline float
    Pow(
        _In_ float Base,
        _In_ float Exponent
        ) noexcept
    {
        return static_cast< float >(
            Crt::Math::Pow( static_cast< double >( Base ), static_cast< double >( Exponent ) )
        );
    }

    [[nodiscard]]
    inline double
    Atan2(
        _In_ double Y,
        _In_ double X
        ) noexcept
    {
        return Crt::Math::Atan2( Y, X );
    }

    [[nodiscard]]
    inline float
    Atan2(
        _In_ float Y,
        _In_ float X
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Atan2( static_cast< double >( Y ), static_cast< double >( X ) ) );
    }

    [[nodiscard]]
    inline double
    Hypot(
        _In_ double Left,
        _In_ double Right
        ) noexcept
    {
        return Crt::Math::Hypot( Left, Right );
    }

    [[nodiscard]]
    inline float
    Hypot(
        _In_ float Left,
        _In_ float Right
        ) noexcept
    {
        return static_cast< float >(
            Crt::Math::Hypot( static_cast< double >( Left ), static_cast< double >( Right ) )
        );
    }

    [[nodiscard]]
    inline double
    Fmod(
        _In_ double Left,
        _In_ double Right
        ) noexcept
    {
        return Crt::Math::Fmod( Left, Right );
    }

    [[nodiscard]]
    inline float
    Fmod(
        _In_ float Left,
        _In_ float Right
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Fmod( static_cast< double >( Left ), static_cast< double >( Right ) ) );
    }

    [[nodiscard]]
    inline double
    Copysign(
        _In_ double Magnitude,
        _In_ double Sign
        ) noexcept
    {
        return Crt::Math::Copysign( Magnitude, Sign );
    }

    [[nodiscard]]
    inline float
    Copysign(
        _In_ float Magnitude,
        _In_ float Sign
        ) noexcept
    {
        return static_cast< float >(
            Crt::Math::Copysign( static_cast< double >( Magnitude ), static_cast< double >( Sign ) )
        );
    }

    [[nodiscard]]
    inline double
    Fmin(
        _In_ double Left,
        _In_ double Right
        ) noexcept
    {
        return Crt::Math::Fmin( Left, Right );
    }

    [[nodiscard]]
    inline float
    Fmin(
        _In_ float Left,
        _In_ float Right
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Fmin( static_cast< double >( Left ), static_cast< double >( Right ) ) );
    }

    [[nodiscard]]
    inline double
    Fmax(
        _In_ double Left,
        _In_ double Right
        ) noexcept
    {
        return Crt::Math::Fmax( Left, Right );
    }

    [[nodiscard]]
    inline float
    Fmax(
        _In_ float Left,
        _In_ float Right
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Fmax( static_cast< double >( Left ), static_cast< double >( Right ) ) );
    }

    [[nodiscard]]
    inline double
    Fdim(
        _In_ double Left,
        _In_ double Right
        ) noexcept
    {
        return Crt::Math::Fdim( Left, Right );
    }

    [[nodiscard]]
    inline float
    Fdim(
        _In_ float Left,
        _In_ float Right
        ) noexcept
    {
        return static_cast< float >( Crt::Math::Fdim( static_cast< double >( Left ), static_cast< double >( Right ) ) );
    }

    [[nodiscard]]
    inline double
    Abs(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::Fabs( Value );
    }

    [[nodiscard]]
    inline float
    Abs(
        _In_ float Value
        ) noexcept
    {
        return BitCast< float >( BitCast< ULONG >( Value ) & 0x7FFFFFFFUL );
    }

    [[nodiscard]]
    inline LONG64
    LlRound(
        _In_ double Value
        ) noexcept
    {
        return Crt::Math::LlRound( Value );
    }

    [[nodiscard]]
    inline double
    Modf(
        _In_ double Value,
        _Out_ double* Integer
        ) noexcept
    {
        return Crt::Math::Modf( Value, Integer );
    }

    [[nodiscard]]
    inline double
    Frexp(
        _In_ double Value,
        _Out_ INT* Exponent
        ) noexcept
    {
        return Crt::Math::Frexp( Value, Exponent );
    }

    [[nodiscard]]
    inline double
    Ldexp(
        _In_ double Value,
        _In_ INT Exponent
        ) noexcept
    {
        return Crt::Math::Ldexp( Value, Exponent );
    }

    [[nodiscard]]
    inline double
    NextAfter(
        _In_ double From,
        _In_ double Toward
        ) noexcept
    {
        return Crt::Math::NextAfter( From, Toward );
    }

    [[nodiscard]]
    constexpr bool
    IsNan(
        _In_ double Value
        ) noexcept
    {
        return ( BitCast< ULONG64 >( Value ) << 1 ) > ( 0x7FF0000000000000ULL << 1 );
    }

    [[nodiscard]]
    constexpr bool
    IsNan(
        _In_ float Value
        ) noexcept
    {
        return ( BitCast< ULONG >( Value ) << 1 ) > ( 0x7F800000UL << 1 );
    }

    [[nodiscard]]
    constexpr bool
    IsInf(
        _In_ double Value
        ) noexcept
    {
        return ( BitCast< ULONG64 >( Value ) << 1 ) == ( 0x7FF0000000000000ULL << 1 );
    }

    [[nodiscard]]
    constexpr bool
    IsInf(
        _In_ float Value
        ) noexcept
    {
        return ( BitCast< ULONG >( Value ) << 1 ) == ( 0x7F800000UL << 1 );
    }

    [[nodiscard]]
    constexpr bool
    IsFinite(
        _In_ double Value
        ) noexcept
    {
        return ( BitCast< ULONG64 >( Value ) & 0x7FF0000000000000ULL ) != 0x7FF0000000000000ULL;
    }

    [[nodiscard]]
    constexpr bool
    IsFinite(
        _In_ float Value
        ) noexcept
    {
        return ( BitCast< ULONG >( Value ) & 0x7F800000UL ) != 0x7F800000UL;
    }

    [[nodiscard]]
    constexpr bool
    IsNormal(
        _In_ double Value
        ) noexcept
    {
        const ULONG64 Field = BitCast< ULONG64 >( Value ) & 0x7FF0000000000000ULL;

        return Field != 0 && Field != 0x7FF0000000000000ULL;
    }

    [[nodiscard]]
    constexpr bool
    SignBit(
        _In_ double Value
        ) noexcept
    {
        return ( BitCast< ULONG64 >( Value ) >> 63 ) != 0;
    }

    [[nodiscard]]
    constexpr bool
    SignBit(
        _In_ float Value
        ) noexcept
    {
        return ( BitCast< ULONG >( Value ) >> 31 ) != 0;
    }
}
