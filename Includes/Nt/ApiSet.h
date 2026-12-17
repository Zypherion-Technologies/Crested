#pragma once

#include "Nt/Process.h"

namespace Nt
{
    struct ApiSetNamespace
    {
        ULONG Version;
        ULONG Size;
        ULONG Flags;
        ULONG Count;
        ULONG EntryOffset;
        ULONG HashOffset;
        ULONG HashFactor;
    };

    struct ApiSetNamespaceEntry
    {
        ULONG Flags;
        ULONG NameOffset;
        ULONG NameLength;
        ULONG HashedLength;
        ULONG ValueOffset;
        ULONG ValueCount;
    };

    struct ApiSetHashEntry
    {
        ULONG Hash;
        ULONG Index;
    };

    struct ApiSetValueEntry
    {
        ULONG Flags;
        ULONG NameOffset;
        ULONG NameLength;
        ULONG ValueOffset;
        ULONG ValueLength;
    };

    inline constexpr ULONG ApiSetSchemaVersion = 6;

    [[nodiscard]]
    BOOLEAN
    IsApiSetName(
        _In_z_ PCWSTR Name
        ) noexcept;

    [[nodiscard]]
    BOOLEAN
    ResolveApiSet(
        _In_z_ PCWSTR Name,
        _In_opt_z_ PCWSTR ParentName,
        _Out_ PUNICODE_STRING Host
        ) noexcept;
}
