#pragma once

#include "Crt/Core/Compiler.h"

#if defined( CRT_KERNEL_MODE )

#include <intrin.h>
#include <ntifs.h>
#include <ntimage.h>
#include <stdarg.h>

#ifndef va_copy
#define va_copy( Destination, Source ) ( ( Destination ) = ( Source ) )
#endif

#else

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#ifndef WINVER
#define WINVER 0x0A00
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <intrin.h>
#include <stdarg.h>
#include <windows.h>

#endif

#if defined( CRT_COMPILER_MSVC )
#pragma intrinsic( _byteswap_uint64, _ReturnAddress )
#endif

#ifndef FAST_FAIL_RANGE_CHECK_FAILURE
#define FAST_FAIL_RANGE_CHECK_FAILURE 8
#endif

#if defined( CRT_ABI_GNU )
#undef UNREFERENCED_PARAMETER
#define UNREFERENCED_PARAMETER( Parameter ) ( ( VOID )( Parameter ) )
#endif
