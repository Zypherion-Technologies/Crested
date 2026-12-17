#pragma once

#include "Crt/Core/Platform.h"

#include <stddef.h>
#include <winternl.h>

namespace Nt
{
    struct ProcessEnvironmentBlock
    {
        BOOLEAN                      InheritedAddressSpace;
        BOOLEAN                      ReadImageFileExecOptions;
        BOOLEAN                      BeingDebugged;
        UCHAR                        BitField;
        HANDLE                       Mutant;
        PVOID                        ImageBaseAddress;
        PPEB_LDR_DATA                Ldr;
        PRTL_USER_PROCESS_PARAMETERS ProcessParameters;
        PVOID                        SubSystemData;
        PVOID                        ProcessHeap;
        PVOID                        FastPebLock;
        PVOID                        AtlThunkSListPtr;
        PVOID                        IFEOKey;
        ULONG                        CrossProcessFlags;
        PVOID                        KernelCallbackTable;
        ULONG                        SystemReserved;
        ULONG                        AtlThunkSListPtr32;
        PVOID                        ApiSetMap;
        ULONG                        TlsExpansionCounter;
        PVOID                        TlsBitmap;
        ULONG                        TlsBitmapBits[ 2 ];
        PVOID                        ReadOnlySharedMemoryBase;
        PVOID                        SharedData;
        PVOID*                       ReadOnlyStaticServerData;
        PVOID                        AnsiCodePageData;
        PVOID                        OemCodePageData;
        PVOID                        UnicodeCaseTableData;
        ULONG                        NumberOfProcessors;
        ULONG                        NtGlobalFlag;
        LARGE_INTEGER                CriticalSectionTimeout;
        SIZE_T                       HeapSegmentReserve;
        SIZE_T                       HeapSegmentCommit;
        SIZE_T                       HeapDeCommitTotalFreeThreshold;
        SIZE_T                       HeapDeCommitFreeBlockThreshold;
        ULONG                        NumberOfHeaps;
        ULONG                        MaximumNumberOfHeaps;
        PVOID*                       ProcessHeaps;
        PVOID                        GdiSharedHandleTable;
        PVOID                        ProcessStarterHelper;
        ULONG                        GdiDCAttributeList;
        PRTL_CRITICAL_SECTION        LoaderLock;
    };

    static_assert( offsetof( ProcessEnvironmentBlock, BeingDebugged ) == offsetof( PEB, BeingDebugged ) );
    static_assert( offsetof( ProcessEnvironmentBlock, Ldr ) == offsetof( PEB, Ldr ) );
    static_assert( offsetof( ProcessEnvironmentBlock, ProcessParameters ) == offsetof( PEB, ProcessParameters ) );
#if defined( CRT_ARCH_X64 )
    static_assert( offsetof( ProcessEnvironmentBlock, ApiSetMap ) == 0x68 );
    static_assert( offsetof( ProcessEnvironmentBlock, LoaderLock ) == 0x110 );
#else
    static_assert( offsetof( ProcessEnvironmentBlock, ApiSetMap ) == 0x38 );
    static_assert( offsetof( ProcessEnvironmentBlock, LoaderLock ) == 0xA0 );
#endif

    [[nodiscard]]
    PTEB
    CurrentTeb(
        VOID
        ) noexcept;

    [[nodiscard]]
    PPEB
    CurrentPeb(
        VOID
        ) noexcept;

    [[nodiscard]]
    ProcessEnvironmentBlock*
    CurrentProcessEnvironmentBlock(
        VOID
        ) noexcept;
}
