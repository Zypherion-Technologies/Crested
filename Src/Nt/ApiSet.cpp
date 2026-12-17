#include "Nt/ApiSet.h"
#include "Crt/Text/String.h"

static WCHAR
FoldCase(
    _In_ WCHAR Character
    ) noexcept
{
    if ( Character >= L'A' && Character <= L'Z' )
    {
        return static_cast< WCHAR >( Character - L'A' + L'a' );
    }

    return Character;
}

static BOOLEAN
EqualIgnoringCase(
    _In_reads_( Length ) PCWSTR Left,
    _In_reads_( Length ) PCWSTR Right,
    _In_ SIZE_T Length
    ) noexcept
{
    for ( SIZE_T Index = 0; Index < Length; Index++ )
    {
        if ( FoldCase( Left[ Index ] ) != FoldCase( Right[ Index ] ) )
        {
            return FALSE;
        }
    }

    return TRUE;
}

BOOLEAN
Nt::IsApiSetName(
    _In_z_ PCWSTR Name
    ) noexcept
{
    return wcsnlen( Name, 4 ) == 4 &&
                   ( EqualIgnoringCase( Name, L"api-", 4 ) != FALSE || EqualIgnoringCase( Name, L"ext-", 4 ) != FALSE )
               ? TRUE
               : FALSE;
}

static BOOLEAN
IsInSchema(
    _In_ const Nt::ApiSetNamespace* Namespace,
    _In_ ULONG Offset,
    _In_ ULONG64 Length
    ) noexcept
{
    return Offset <= Namespace->Size && Length <= Namespace->Size - Offset ? TRUE : FALSE;
}

BOOLEAN
Nt::ResolveApiSet(
    _In_z_ PCWSTR Name,
    _In_opt_z_ PCWSTR ParentName,
    _Out_ PUNICODE_STRING Host
    ) noexcept
{
    *Host = {};

    if ( Nt::IsApiSetName( Name ) == FALSE )
    {
        return FALSE;
    }

    const Nt::ApiSetNamespace* Namespace =
        static_cast< const Nt::ApiSetNamespace* >( Nt::CurrentProcessEnvironmentBlock()->ApiSetMap );

    if ( Namespace == nullptr || Namespace->Version != Nt::ApiSetSchemaVersion )
    {
        return FALSE;
    }

    SIZE_T Length = wcslen( Name );

    if ( Length >= 4 && EqualIgnoringCase( Name + Length - 4, L".dll", 4 ) != FALSE )
    {
        Length -= 4;
    }

    SIZE_T HashedLength = Length;

    while ( HashedLength != 0 && Name[ HashedLength - 1 ] != L'-' )
    {
        HashedLength--;
    }

    if ( HashedLength == 0 )
    {
        return FALSE;
    }

    HashedLength--;

    const UCHAR* Base = reinterpret_cast< const UCHAR* >( Namespace );
    ULONG        Hash = 0;

    for ( SIZE_T Index = 0; Index < HashedLength; Index++ )
    {
        Hash = Hash * Namespace->HashFactor + FoldCase( Name[ Index ] );
    }

    if ( IsInSchema( Namespace, Namespace->HashOffset, Namespace->Count * sizeof( Nt::ApiSetHashEntry ) ) == FALSE ||
         IsInSchema( Namespace, Namespace->EntryOffset, Namespace->Count * sizeof( Nt::ApiSetNamespaceEntry ) ) ==
             FALSE )
    {
        return FALSE;
    }

    const Nt::ApiSetHashEntry* Hashes = reinterpret_cast< const Nt::ApiSetHashEntry* >( Base + Namespace->HashOffset );
    const Nt::ApiSetNamespaceEntry* Entries =
        reinterpret_cast< const Nt::ApiSetNamespaceEntry* >( Base + Namespace->EntryOffset );
    const Nt::ApiSetNamespaceEntry* Entry = nullptr;
    ULONG                           Low   = 0;
    ULONG                           High  = Namespace->Count;

    while ( Low < High )
    {
        const ULONG Middle = Low + ( High - Low ) / 2;

        if ( Hash < Hashes[ Middle ].Hash )
        {
            High = Middle;
        }
        else if ( Hash > Hashes[ Middle ].Hash )
        {
            Low = Middle + 1;
        }
        else
        {
            Entry = Hashes[ Middle ].Index < Namespace->Count ? Entries + Hashes[ Middle ].Index : nullptr;
            break;
        }
    }

    if (
        Entry == nullptr                                                                                         ||
        Entry->HashedLength != HashedLength * sizeof( WCHAR )                                                    ||
        IsInSchema( Namespace, Entry->NameOffset, Entry->HashedLength ) == FALSE                                 ||
        EqualIgnoringCase( reinterpret_cast< PCWSTR >( Base + Entry->NameOffset ), Name, HashedLength ) == FALSE ||
        Entry->ValueCount == 0                                                                                   ||
        IsInSchema( Namespace, Entry->ValueOffset, Entry->ValueCount * sizeof( Nt::ApiSetValueEntry ) ) == FALSE
       )
    {
        return FALSE;
    }

    const Nt::ApiSetValueEntry* Values   = reinterpret_cast< const Nt::ApiSetValueEntry* >( Base + Entry->ValueOffset );
    const Nt::ApiSetValueEntry* Selected = Values;

    if ( ParentName != nullptr )
    {
        const SIZE_T ParentLength = wcslen( ParentName );

        for ( ULONG Index = 1; Index < Entry->ValueCount; Index++ )
        {
            const PCWSTR Importer = reinterpret_cast< PCWSTR >( Base + Values[ Index ].NameOffset );

            if (
                Values[ Index ].NameLength == ParentLength * sizeof( WCHAR )                             &&
                IsInSchema( Namespace, Values[ Index ].NameOffset, Values[ Index ].NameLength ) != FALSE &&
                EqualIgnoringCase( Importer, ParentName, ParentLength ) != FALSE
               )
            {
                Selected = Values + Index;
                break;
            }
        }
    }

    if (
        Selected->ValueLength == 0                                                     ||
        Selected->ValueLength > 0xFFFE                                                 ||
        IsInSchema( Namespace, Selected->ValueOffset, Selected->ValueLength ) == FALSE
       )
    {
        return FALSE;
    }

    Host->Buffer        = const_cast< PWSTR >( reinterpret_cast< PCWSTR >( Base + Selected->ValueOffset ) );
    Host->Length        = static_cast< USHORT >( Selected->ValueLength );
    Host->MaximumLength = Host->Length;

    return TRUE;
}
