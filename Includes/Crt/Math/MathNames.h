#pragma once

#include "Crt/Core/Platform.h"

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

#if defined( CRT_ARCH_X64 )
extern "C"
{
    float
    __cdecl
    acosf(
        _In_ float Value
        );

    float
    __cdecl
    asinf(
        _In_ float Value
        );

    float
    __cdecl
    atanf(
        _In_ float Value
        );

    float
    __cdecl
    ceilf(
        _In_ float Value
        );

    float
    __cdecl
    cosf(
        _In_ float Value
        );

    float
    __cdecl
    coshf(
        _In_ float Value
        );

    float
    __cdecl
    expf(
        _In_ float Value
        );

    float
    __cdecl
    floorf(
        _In_ float Value
        );

    float
    __cdecl
    logf(
        _In_ float Value
        );

    float
    __cdecl
    log10f(
        _In_ float Value
        );

    float
    __cdecl
    log2f(
        _In_ float Value
        );

    float
    __cdecl
    sinf(
        _In_ float Value
        );

    float
    __cdecl
    sinhf(
        _In_ float Value
        );

    float
    __cdecl
    sqrtf(
        _In_ float Value
        );

    float
    __cdecl
    tanf(
        _In_ float Value
        );

    float
    __cdecl
    tanhf(
        _In_ float Value
        );

    double
    __cdecl
    log2(
        _In_ double Value
        );

    float
    __cdecl
    atan2f(
        _In_ float Y,
        _In_ float X
        );

    float
    __cdecl
    fmodf(
        _In_ float Left,
        _In_ float Right
        );

    float
    __cdecl
    powf(
        _In_ float Base,
        _In_ float Exponent
        );
}
#endif
#endif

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
#endif
