cmake_minimum_required( VERSION 3.28 )

project( Custom LANGUAGES CXX )

set( CMAKE_CXX_STANDARD 20 )
set( CMAKE_CXX_STANDARD_REQUIRED ON )
set( CMAKE_CXX_EXTENSIONS OFF )
set( CMAKE_EXPORT_COMPILE_COMMANDS ON )
set( CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}" )

if ( CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC" )
    set( CUSTOM_ABI "MSVC" )
else()
    set( CUSTOM_ABI "GNU" )
endif()

if ( CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" )
    set( CUSTOM_FRONTEND "MSVC" )
else()
    set( CUSTOM_FRONTEND "GNU" )
endif()

if ( CMAKE_SIZEOF_VOID_P EQUAL 4 )
    set( CUSTOM_ARCH "x86" )
else()
    set( CUSTOM_ARCH "x64" )
endif()

# Builds with the MSVC front end (cl, clang-cl) assemble every MASM source with ml or ml64. The GNU front end uses
# the naked functions in Src/Crt and assembles only the SIMD routines, with llvm-ml64 from LLVM.
if ( CUSTOM_FRONTEND STREQUAL "MSVC" )
    enable_language( ASM_MASM )
    set( CUSTOM_MASM ON )
else()
    if ( NOT CMAKE_ASM_MASM_COMPILER )
        find_program(
            CUSTOM_LLVM_ML
            NAMES llvm-ml64 llvm-ml
            HINTS "$ENV{ProgramFiles}/LLVM/bin" "C:/Program Files/LLVM/bin"
        )

        if ( NOT CUSTOM_LLVM_ML )
            message( FATAL_ERROR "Custom: the GNU front end needs llvm-ml64 (LLVM) to assemble Asm/Crt/Simd/*.asm." )
        endif()

        set( CMAKE_ASM_MASM_COMPILER "${CUSTOM_LLVM_ML}" )
    endif()

    enable_language( ASM_MASM )
    set( CUSTOM_MASM OFF )

    # llvm-ml has no /Zi. CMake adds it through the flags and, for the MSVC ABI, the debug information format.
    string( REPLACE "/Zi" "" CMAKE_ASM_MASM_FLAGS_DEBUG "${CMAKE_ASM_MASM_FLAGS_DEBUG}" )
    string( REPLACE "/Zi" "" CMAKE_ASM_MASM_FLAGS_RELWITHDEBINFO "${CMAKE_ASM_MASM_FLAGS_RELWITHDEBINFO}" )
    set( CMAKE_ASM_MASM_COMPILE_OPTIONS_MSVC_DEBUG_INFORMATION_FORMAT_ProgramDatabase "" )
    set( CMAKE_ASM_MASM_COMPILE_OPTIONS_MSVC_DEBUG_INFORMATION_FORMAT_EditAndContinue "" )
    set( CMAKE_ASM_MASM_COMPILE_OPTIONS_MSVC_DEBUG_INFORMATION_FORMAT_Embedded "" )
endif()

# Each SIMD routine has its own file (so the linker adds only the routines a program calls), and all of them
# include the shared macros from Asm/Crt/Simd/Simd.inc. llvm-ml searches only the /I folders for it.
add_compile_options( "$<$<COMPILE_LANGUAGE:ASM_MASM>:/I${CMAKE_SOURCE_DIR}/Asm/Crt/Simd>" )

# x86 images are linked with /SAFESEH, so every MASM object must be assembled with it.
if ( CUSTOM_ARCH STREQUAL "x86" )
    add_compile_options( "$<$<COMPILE_LANGUAGE:ASM_MASM>:/safeseh>" )
endif()

if ( CUSTOM_ARCH STREQUAL "x86" AND NOT CUSTOM_MASM )
    message( FATAL_ERROR "Custom: x86 builds need the MSVC front end (cl or clang-cl) and MASM." )
endif()

message(
    STATUS
    "Custom: compiler ${CMAKE_CXX_COMPILER_ID}, ABI ${CUSTOM_ABI}, front end ${CUSTOM_FRONTEND}, arch ${CUSTOM_ARCH}"
)

if ( CUSTOM_FRONTEND STREQUAL "MSVC" )
    set( CMAKE_CXX_STANDARD_LIBRARIES "" )
    string( REPLACE "/EHsc" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}" )
    string( REPLACE "/GR" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}" )
    string( REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}" )
endif()

add_library( CustomOptions INTERFACE )
target_include_directories( CustomOptions INTERFACE "${CMAKE_SOURCE_DIR}/Includes" )
target_compile_definitions( CustomOptions INTERFACE UNICODE _UNICODE )

if ( CUSTOM_FRONTEND STREQUAL "MSVC" )
    target_compile_options( CustomOptions INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/permissive-;/utf-8;/Zc:__cplusplus>" )
else()
    target_compile_options( CustomOptions INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Werror>" )

    # GCC reports heap memory written through placement new as possibly uninitialized.
    if ( CMAKE_CXX_COMPILER_ID STREQUAL "GNU" )
        target_compile_options( CustomOptions INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:-Wno-maybe-uninitialized>" )
    endif()
endif()

add_library( CustomFreestanding INTERFACE )
target_link_libraries( CustomFreestanding INTERFACE CustomOptions )

if ( CUSTOM_FRONTEND STREQUAL "MSVC" )
    target_compile_options(
        CustomFreestanding
        INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:/GR-;/EHs-c-;/GS;/Zl;/Zc:threadSafeInit-;/guard:cf>"
    )
else()
    target_compile_options(
        CustomFreestanding
        INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fno-threadsafe-statics;-fstack-protector-strong>"
    )
endif()

#
# Control Flow Guard with the MSVC ABI: the runtime is compiled with it, so a program or driver built with
# /guard:cf gets checks in the runtime as well, and the tests and the driver are linked with it. The load
# configuration the loader reads for it is in Src/Crt/Security/LoadConfig.cpp.
#
if ( CUSTOM_FRONTEND STREQUAL "GNU" AND CUSTOM_ABI STREQUAL "MSVC" )
    target_compile_options( CustomFreestanding INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-Xclang -cfguard>" )
endif()

function( custom_freestanding_runtime Name )
    if ( CUSTOM_FRONTEND STREQUAL "MSVC" )
        set_target_properties( ${Name} PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded" )
    else()
        set_target_properties( ${Name} PROPERTIES MSVC_RUNTIME_LIBRARY "" )
    endif()
endfunction()

set( CUSTOM_USER_ONLY_SOURCES
    "${CMAKE_SOURCE_DIR}/Src/Crt/Startup/CommandLine.cpp"
    "${CMAKE_SOURCE_DIR}/Src/Crt/Startup/MainStartup.cpp"
    "${CMAKE_SOURCE_DIR}/Src/Crt/Startup/WideMainStartup.cpp"
    "${CMAKE_SOURCE_DIR}/Src/Crt/Startup/Startup.cpp"
    "${CMAKE_SOURCE_DIR}/Src/Crt/Startup/ThreadLocal.cpp"
    "${CMAKE_SOURCE_DIR}/Src/Nt/ApiSet.cpp"
    "${CMAKE_SOURCE_DIR}/Src/Nt/Process.cpp"
    "${CMAKE_SOURCE_DIR}/Src/Pe/ImportResolver.cpp"
)
set( CUSTOM_KERNEL_ONLY_SOURCES "${CMAKE_SOURCE_DIR}/Src/Crt/Startup/DriverStartup.cpp" )

function( custom_area_sources Result Area Excluded )
    file( GLOB_RECURSE Sources CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/Src/${Area}/*.cpp" )
    file( GLOB_RECURSE Headers CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/Includes/${Area}/*.h" )
    list( REMOVE_ITEM Sources ${${Excluded}} )
    set( ${Result} ${Sources} ${Headers} PARENT_SCOPE )
endfunction()

function( custom_assembly_sources Result )
    if ( CUSTOM_MASM )
        file( GLOB Sources CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/Asm/Crt/*.asm" "${CMAKE_SOURCE_DIR}/Asm/Crt/Simd/*.asm" )

        if ( NOT CUSTOM_ARCH STREQUAL "x86" )
            list( REMOVE_ITEM Sources "${CMAKE_SOURCE_DIR}/Asm/Crt/Arithmetic.asm" )
        endif()
    else()
        file( GLOB Sources CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/Asm/Crt/Simd/*.asm" )
        list( APPEND Sources "${CMAKE_SOURCE_DIR}/Asm/Crt/Math.asm" )
    endif()

    set( ${Result} ${Sources} PARENT_SCOPE )
endfunction()

function( custom_library Name )
    custom_area_sources( Sources ${Name} CUSTOM_KERNEL_ONLY_SOURCES )
    add_library( ${Name} STATIC ${Sources} )
    target_link_libraries( ${Name} PUBLIC CustomFreestanding )
    custom_freestanding_runtime( ${Name} )
endfunction()

custom_library( Crt )
custom_library( Std )
custom_library( Nt )
custom_library( Pe )
custom_library( Io )

target_link_libraries( Std PUBLIC Crt )
target_link_libraries( Nt PUBLIC Crt )
target_link_libraries( Pe PUBLIC Nt Crt )
target_link_libraries( Io PUBLIC Pe Std Nt Crt )

custom_assembly_sources( AssemblySources )
target_sources( Crt PRIVATE ${AssemblySources} )

if ( CUSTOM_MASM )
    target_compile_definitions( Crt PRIVATE CRT_MASM )

endif()

#
# The MinGW-w64 headers declare most C runtime functions as imported from a DLL (_CRTIMP). An empty _CRTIMP makes the
# declarations plain inside the runtime, so it can define the functions; code compiled with the headers reaches them
# through the __imp_ pointers the runtime defines next to each one (CRT_IMPORT_POINTER).
#
if ( CUSTOM_ABI STREQUAL "GNU" )
    target_compile_definitions( Crt PRIVATE _CRTIMP= )
endif()

if ( CUSTOM_FRONTEND STREQUAL "GNU" )
    target_compile_options( Crt PRIVATE -fno-builtin )

    if ( CMAKE_CXX_COMPILER_ID STREQUAL "GNU" )
        target_compile_options( Crt PRIVATE -fno-tree-loop-distribute-patterns )
    endif()
endif()

target_link_libraries( Crt PUBLIC kernel32 )

option( CUSTOM_KERNEL "Build the kernel-mode runtime" ON )

set( CUSTOM_KERNEL_READY OFF )
set( KernelKitVersion "" )
set( VcToolsRoot "" )

if ( CUSTOM_KERNEL AND NOT ( CUSTOM_FRONTEND STREQUAL "MSVC" AND CUSTOM_ARCH STREQUAL "x64" ) )
    message( STATUS "Custom: kernel mode skipped, it needs cl or clang-cl targeting x64" )
elseif ( CUSTOM_KERNEL )
    set( KitsRoots "$ENV{WindowsSdkDir}" "$ENV{ProgramFiles\(x86\)}/Windows Kits/10" "C:/Program Files (x86)/Windows Kits/10" )
    set( KernelKitRoot "" )
    set( KernelKitVersion "" )

    foreach( Root IN LISTS KitsRoots )
        if ( Root STREQUAL "" OR NOT EXISTS "${Root}/Include" )
            continue()
        endif()

        file( GLOB Candidates LIST_DIRECTORIES true "${Root}/Include/10.*" )

        foreach( Candidate IN LISTS Candidates )
            get_filename_component( Version "${Candidate}" NAME )

            if ( EXISTS "${Candidate}/km/ntddk.h" AND EXISTS "${Root}/Lib/${Version}/km/x64/ntoskrnl.lib" )
                if ( KernelKitVersion STREQUAL "" OR Version VERSION_GREATER KernelKitVersion )
                    file( TO_CMAKE_PATH "${Root}" KernelKitRoot )
                    set( KernelKitVersion "${Version}" )
                endif()
            endif()
        endforeach()

        if ( NOT KernelKitVersion STREQUAL "" )
            break()
        endif()
    endforeach()

    file( TO_CMAKE_PATH "$ENV{VCToolsInstallDir}" VcToolsRoot )
endif()

if ( CUSTOM_KERNEL AND NOT KernelKitVersion STREQUAL "" AND EXISTS "${VcToolsRoot}/include/intrin.h" )
    set( CUSTOM_KERNEL_READY ON )
elseif ( CUSTOM_KERNEL AND CUSTOM_FRONTEND STREQUAL "MSVC" AND CUSTOM_ARCH STREQUAL "x64" )
    message( STATUS "Custom: kernel mode skipped, no WDK headers or no Visual Studio developer environment" )
endif()

if ( CUSTOM_KERNEL_READY )
    message( STATUS "Custom: kernel mode with WDK ${KernelKitVersion}" )

    set( KernelInclude "${KernelKitRoot}/Include/${KernelKitVersion}" )
    set( KernelLibrary "${KernelKitRoot}/Lib/${KernelKitVersion}/km/x64" )

    add_library( CustomKernelOptions INTERFACE )
    target_include_directories( CustomKernelOptions INTERFACE "${CMAKE_SOURCE_DIR}/Includes" )
    target_include_directories(
        CustomKernelOptions
        SYSTEM
        INTERFACE "${KernelInclude}/km/crt" "${KernelInclude}/km" "${KernelInclude}/shared" "${VcToolsRoot}/include"
    )
    target_compile_definitions(
        CustomKernelOptions
        INTERFACE
        UNICODE
        _UNICODE
        _WIN64
        _AMD64_
        AMD64
        NTDDI_VERSION=0x0A000008
        _WIN32_WINNT=0x0A00
        WINVER=0x0A00
    )

    # /X drops the user-mode INCLUDE paths of the developer environment. The kernel CRT headers must win.
    target_compile_options(
        CustomKernelOptions
        INTERFACE
        "$<$<COMPILE_LANGUAGE:CXX>:/kernel;/X;/W4;/WX;/permissive-;/utf-8;/Zc:__cplusplus;/GR-;/EHs-c-;/GS;/Zl;/Zc:threadSafeInit-;/guard:cf>"
    )

    # Kernel-mode operator new returns null when the pool is empty. clang assumes it cannot, unless -fcheck-new is set.
    if ( CMAKE_CXX_COMPILER_ID STREQUAL "Clang" )
        target_compile_options( CustomKernelOptions INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:/clang:-fcheck-new>" )
    endif()

    set( KernelSources "" )

    foreach( Area IN ITEMS Crt Std Nt Pe Io )
        custom_area_sources( AreaSources ${Area} CUSTOM_USER_ONLY_SOURCES )
        list( APPEND KernelSources ${AreaSources} )
    endforeach()

    add_library( KernelRuntime STATIC ${KernelSources} )
    target_link_libraries( KernelRuntime PUBLIC CustomKernelOptions )
    set_target_properties( KernelRuntime PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded" )

    if ( CUSTOM_MASM )
        target_sources( KernelRuntime PRIVATE ${AssemblySources} )
        target_compile_definitions( KernelRuntime PRIVATE CRT_MASM )
        target_compile_options( KernelRuntime PRIVATE "$<$<COMPILE_LANGUAGE:ASM_MASM>:/DCRT_KERNEL_MODE>" )
    endif()
endif()

enable_testing()

if ( EXISTS "${CMAKE_SOURCE_DIR}/Tests/CMakeLists.txt" )
    add_subdirectory( Tests )
endif()
