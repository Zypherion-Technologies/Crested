#pragma once

#include "Crt/Core/Platform.h"

extern "C"
{
    double
    __cdecl
    CrtSquareRoot(
        _In_ double Value
        );

    float
    __cdecl
    CrtSquareRootFloat(
        _In_ float Value
        );

    double
    __cdecl
    CrtFloor(
        _In_ double Value
        );

    double
    __cdecl
    CrtCeil(
        _In_ double Value
        );

    double
    __cdecl
    CrtTrunc(
        _In_ double Value
        );

    double
    __cdecl
    CrtRint(
        _In_ double Value
        );
}

namespace Crt::Math
{
    double
    Sqrt(
        _In_ double Value
        ) noexcept;

    double
    Cbrt(
        _In_ double Value
        ) noexcept;

    double
    Hypot(
        _In_ double Left,
        _In_ double Right
        ) noexcept;

    double
    Exp(
        _In_ double Value
        ) noexcept;

    double
    Exp2(
        _In_ double Value
        ) noexcept;

    double
    Expm1(
        _In_ double Value
        ) noexcept;

    double
    Log(
        _In_ double Value
        ) noexcept;

    double
    Log2(
        _In_ double Value
        ) noexcept;

    double
    Log10(
        _In_ double Value
        ) noexcept;

    double
    Log1p(
        _In_ double Value
        ) noexcept;

    double
    Pow(
        _In_ double Base,
        _In_ double Exponent
        ) noexcept;

    double
    Sin(
        _In_ double Value
        ) noexcept;

    double
    Cos(
        _In_ double Value
        ) noexcept;

    double
    Tan(
        _In_ double Value
        ) noexcept;

    double
    Asin(
        _In_ double Value
        ) noexcept;

    double
    Acos(
        _In_ double Value
        ) noexcept;

    double
    Atan(
        _In_ double Value
        ) noexcept;

    double
    Atan2(
        _In_ double Y,
        _In_ double X
        ) noexcept;

    double
    Sinh(
        _In_ double Value
        ) noexcept;

    double
    Cosh(
        _In_ double Value
        ) noexcept;

    double
    Tanh(
        _In_ double Value
        ) noexcept;

    double
    Asinh(
        _In_ double Value
        ) noexcept;

    double
    Acosh(
        _In_ double Value
        ) noexcept;

    double
    Atanh(
        _In_ double Value
        ) noexcept;

    double
    Floor(
        _In_ double Value
        ) noexcept;

    double
    Ceil(
        _In_ double Value
        ) noexcept;

    double
    Trunc(
        _In_ double Value
        ) noexcept;

    double
    Round(
        _In_ double Value
        ) noexcept;

    double
    Rint(
        _In_ double Value
        ) noexcept;

    LONG64
    LlRound(
        _In_ double Value
        ) noexcept;

    LONG64
    LlRint(
        _In_ double Value
        ) noexcept;

    double
    Fmod(
        _In_ double Left,
        _In_ double Right
        ) noexcept;

    double
    Modf(
        _In_ double Value,
        _Out_ double* Integer
        ) noexcept;

    double
    Frexp(
        _In_ double Value,
        _Out_ INT* Exponent
        ) noexcept;

    double
    Ldexp(
        _In_ double Value,
        _In_ INT Exponent
        ) noexcept;

    double
    Copysign(
        _In_ double Magnitude,
        _In_ double Sign
        ) noexcept;

    double
    Fabs(
        _In_ double Value
        ) noexcept;

    double
    Fmin(
        _In_ double Left,
        _In_ double Right
        ) noexcept;

    double
    Fmax(
        _In_ double Left,
        _In_ double Right
        ) noexcept;

    double
    Fdim(
        _In_ double Left,
        _In_ double Right
        ) noexcept;

    double
    NextAfter(
        _In_ double From,
        _In_ double Toward
        ) noexcept;
}
