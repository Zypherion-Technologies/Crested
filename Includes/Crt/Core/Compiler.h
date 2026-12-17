#pragma once

#if defined( __clang__ )
#define CRT_COMPILER_CLANG 1
#define CRT_COMPILER_NAME  "Clang"
#elif defined( __GNUC__ )
#define CRT_COMPILER_GCC  1
#define CRT_COMPILER_NAME "GCC"
#elif defined( _MSC_VER )
#define CRT_COMPILER_MSVC 1
#define CRT_COMPILER_NAME "MSVC"
#else
#error The compiler is not supported.
#endif

#if defined( _MSC_VER )
#define CRT_ABI_MSVC 1
#define CRT_ABI_NAME "MSVC"
#elif defined( __MINGW64__ )
#define CRT_ABI_GNU  1
#define CRT_ABI_NAME "GNU"
#else
#error Only the MSVC and MinGW-w64 ABIs are supported.
#endif

#if defined( _M_X64 ) || defined( __x86_64__ )
#define CRT_ARCH_X64  1
#define CRT_ARCH_NAME "x64"
#elif defined( _M_IX86 ) || defined( __i386__ )
#define CRT_ARCH_X86  1
#define CRT_ARCH_NAME "x86"
#else
#error Only x86 and x64 targets are supported.
#endif

#if defined( CRT_ARCH_X86 ) && defined( CRT_ABI_GNU )
#error MinGW-w64 x86 targets are not supported.
#endif

#if defined( _KERNEL_MODE )
#define CRT_KERNEL_MODE 1
#define CRT_MODE_NAME   "kernel"
#else
#define CRT_USER_MODE 1
#define CRT_MODE_NAME "user"
#endif

#if defined( CRT_KERNEL_MODE ) && !defined( CRT_ARCH_X64 )
#error Kernel mode supports only x64 targets.
#endif

#if defined( CRT_USER_MODE )
#define CRT_USER_CONSTEXPR constexpr
#else
#define CRT_USER_CONSTEXPR
#endif

#if defined( CRT_COMPILER_CLANG ) || defined( CRT_COMPILER_GCC )
#define CRT_COMPILER_GNU_LIKE 1
#endif

#if defined( CRT_COMPILER_MSVC )
#define CRT_FORCEINLINE            __forceinline
#define CRT_NOINLINE               __declspec( noinline )
#define CRT_NORETURN               __declspec( noreturn )
#define CRT_NO_STACK_PROTECTOR     __declspec( safebuffers )
#define CRT_UNREACHABLE()          __assume( 0 )
#define CRT_DEBUG_BREAK()          __debugbreak()
#define CRT_BYTE_SWAP_64( Value )  _byteswap_uint64( Value )
#define CRT_RETURN_ADDRESS()       _ReturnAddress()
#define CRT_HAS_BUILTIN( Name )    0
#define CRT_LIKELY( Expression )   ( Expression )
#define CRT_UNLIKELY( Expression ) ( Expression )
#else
#define CRT_FORCEINLINE            inline __attribute__( ( always_inline ) )
#define CRT_NOINLINE               __attribute__( ( noinline ) )
#define CRT_NORETURN               __attribute__( ( noreturn ) )
#define CRT_NAKED                  __attribute__( ( naked ) )
#define CRT_NO_STACK_PROTECTOR     __attribute__( ( no_stack_protector ) )
#define CRT_UNREACHABLE()          __builtin_unreachable()
#define CRT_DEBUG_BREAK()          __builtin_debugtrap()
#define CRT_BYTE_SWAP_64( Value )  __builtin_bswap64( Value )
#define CRT_RETURN_ADDRESS()       __builtin_return_address( 0 )
#define CRT_HAS_BUILTIN( Name )    __has_builtin( Name )
#define CRT_LIKELY( Expression )   __builtin_expect( !!( Expression ), 1 )
#define CRT_UNLIKELY( Expression ) __builtin_expect( !!( Expression ), 0 )
#endif

#if defined( CRT_COMPILER_GCC )
#undef CRT_DEBUG_BREAK
#define CRT_DEBUG_BREAK() __asm__ __volatile__( "int3" )
#endif

#if defined( CRT_COMPILER_CLANG )
#define CRT_NO_BUILTIN __attribute__( ( no_builtin ) )
#elif defined( CRT_COMPILER_GCC )
#define CRT_NO_BUILTIN __attribute__( ( optimize( "no-tree-loop-distribute-patterns" ) ) )
#else
#define CRT_NO_BUILTIN
#endif

#if defined( CRT_COMPILER_CLANG ) && defined( CRT_ABI_GNU )
#define CRT_LIBRARY_NOTHROW noexcept
#else
#define CRT_LIBRARY_NOTHROW
#endif

#if defined( CRT_ABI_MSVC )
#define CRT_ALLOCATOR __declspec( allocator )
#define CRT_RESTRICT  __declspec( restrict )
#else
#define CRT_ALLOCATOR
#define CRT_RESTRICT
#endif

#if defined( CRT_ABI_MSVC ) && defined( CRT_KERNEL_MODE )
#define CRT_NO_ALIAS __declspec( noalias )
#else
#define CRT_NO_ALIAS
#endif

#if defined( CRT_ABI_GNU )
#define CRT_IMPORT_POINTER( Name ) extern "C" const PVOID __imp_##Name = reinterpret_cast< PVOID >( &( Name ) )
#define CRT_IMPORT_POINTER_OF( Name, Type ) \
    extern "C" const PVOID __imp_##Name = reinterpret_cast< PVOID >( static_cast< Type >( &( Name ) ) )
#else
#define CRT_IMPORT_POINTER( Name )          static_assert( true )
#define CRT_IMPORT_POINTER_OF( Name, Type ) static_assert( true )
#endif

#define CRT_FAST_FAIL( Code ) __fastfail( Code )
