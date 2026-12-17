#pragma once

#include "Crt/Core/Platform.h"

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace Pe
{
    inline constexpr ULONG MaximumRva = 0xFFFFFFFFUL;

    [[nodiscard]]
    PVOID
    GetCurrentImageBase(
        VOID
        ) noexcept;

    [[nodiscard]]
    PIMAGE_FILE_HEADER
    GetFileHeader(
        _In_opt_ PVOID ImageBase
        ) noexcept;

    [[nodiscard]]
    BOOLEAN
    Is64BitImage(
        _In_ PVOID ImageBase
        ) noexcept;

    [[nodiscard]]
    BOOLEAN
    IsNativeImage(
        _In_ PVOID ImageBase
        ) noexcept;

    [[nodiscard]]
    PIMAGE_NT_HEADERS32
    GetNtHeaders32(
        _In_opt_ PVOID ImageBase
        ) noexcept;

    [[nodiscard]]
    PIMAGE_NT_HEADERS64
    GetNtHeaders64(
        _In_opt_ PVOID ImageBase
        ) noexcept;

    [[nodiscard]]
    PIMAGE_NT_HEADERS
    GetNtHeaders(
        _In_opt_ PVOID ImageBase
        ) noexcept;

    [[nodiscard]]
    PVOID
    RvaToAddress(
        _In_ PVOID ImageBase,
        _In_ ULONG Rva
        ) noexcept;

    [[nodiscard]]
    PIMAGE_DATA_DIRECTORY
    GetDataDirectory(
        _In_ PVOID ImageBase,
        _In_ ULONG Index
        ) noexcept;

    [[nodiscard]]
    PVOID
    GetDirectory(
        _In_ PVOID ImageBase,
        _In_ ULONG Index,
        _Out_opt_ PULONG Size
        ) noexcept;

    [[nodiscard]]
    BOOLEAN
    IsInDirectory(
        _In_ PVOID ImageBase,
        _In_ ULONG Index,
        _In_ ULONG Rva
        ) noexcept;

    [[nodiscard]]
    ULONG
    GetImageSize(
        _In_opt_ PVOID ImageBase
        ) noexcept;

    [[nodiscard]]
    BOOLEAN
    IsRangeInImage(
        _In_ PVOID ImageBase,
        _In_ ULONG Rva,
        _In_ ULONG64 Size
        ) noexcept;

    [[nodiscard]]
    PCSTR
    GetImageString(
        _In_ PVOID ImageBase,
        _In_ ULONG Rva,
        _In_ ULONG EndRva
        ) noexcept;
}
