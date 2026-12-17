#include "Crt/Text/Number.h"

extern "C"
{
#if defined( CRT_ABI_MSVC ) && !defined( CRT_HOSTED )
    INT _fltused = 0x9875;
#endif

    VOID
    __cdecl
    CrtFormatFloatBits(
        _In_ ULONG64 Bits,
        _In_ CHAR Conversion,
        _In_ INT Precision,
        _In_ ULONG Flags,
        _Out_ Crt::Internal::FloatText& Text
        )
    {
        Crt::Internal::FormatFloat( __builtin_bit_cast( double, Bits ), Conversion, Precision, Flags, Text );
    }
}

#if defined( CRT_ABI_MSVC )
#pragma section( ".CRT$XFU", long, read )

extern "C" __declspec( allocate( ".CRT$XFU" ) ) const Crt::Internal::FloatFormatRoutine CrtFloatFormatter =
    CrtFormatFloatBits;

#if defined( CRT_ARCH_X86 )
#pragma comment( linker, "/include:_CrtFloatFormatter" )
#else
#pragma comment( linker, "/include:CrtFloatFormatter" )
#endif
#endif
