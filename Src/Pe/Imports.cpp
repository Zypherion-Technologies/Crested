#include "Pe/Imports.h"
#include "Crt/Text/String.h"
#include "Nt/Loader.h"
#include "Pe/Exports.h"
#include "Pe/Image.h"

static BOOLEAN
EqualIgnoringCase(
    _In_z_ PCSTR Left,
    _In_z_ PCSTR Right
    ) noexcept
{
    for ( ;; Left++, Right++ )
    {
        CHAR LeftCharacter  = *Left;
        CHAR RightCharacter = *Right;

        if ( LeftCharacter >= 'A' && LeftCharacter <= 'Z' )
        {
            LeftCharacter = static_cast< CHAR >( LeftCharacter - 'A' + 'a' );
        }

        if ( RightCharacter >= 'A' && RightCharacter <= 'Z' )
        {
            RightCharacter = static_cast< CHAR >( RightCharacter - 'A' + 'a' );
        }

        if ( LeftCharacter != RightCharacter )
        {
            return FALSE;
        }

        if ( LeftCharacter == '\0' )
        {
            return TRUE;
        }
    }
}

static BOOLEAN
MatchImport(
    _In_ const Pe::ImportEntry& Entry,
    _In_opt_ PVOID Context
    ) noexcept
{
    Pe::ImportEntry* Query = static_cast< Pe::ImportEntry* >( Context );

    if (
        Entry.ProcedureName != nullptr                                    &&
        EqualIgnoringCase( Entry.ModuleName, Query->ModuleName ) != FALSE &&
        strcmp( Entry.ProcedureName, Query->ProcedureName ) == 0
       )
    {
        Query->Slot = Entry.Slot;
        return FALSE;
    }

    return TRUE;
}

static BOOLEAN
BindImport(
    _In_ const Pe::ImportEntry& Entry,
    _In_opt_ PVOID Context
    ) noexcept
{
    PBOOLEAN Succeeded = static_cast< PBOOLEAN >( Context );
    PVOID    Module    = Nt::FindModule( Entry.ModuleName );
    PVOID    Address   = nullptr;

    if ( Module != nullptr )
    {
        Address = Entry.ProcedureName != nullptr ? Pe::FindExport( Module, Entry.ProcedureName )
                                                 : Pe::FindExportByOrdinal( Module, Entry.Ordinal );
    }

    if ( Address == nullptr )
    {
        *Succeeded = FALSE;
        return FALSE;
    }

    *Entry.Slot = Address;

    return TRUE;
}

VOID
Pe::EnumerateImports(
    _In_ PVOID ImageBase,
    _In_ ImportCallback Callback,
    _In_opt_ PVOID Context
    ) noexcept
{
    ULONG                    DirectorySize = 0;
    PIMAGE_IMPORT_DESCRIPTOR Descriptor    = static_cast< PIMAGE_IMPORT_DESCRIPTOR >(
        Pe::GetDirectory( ImageBase, IMAGE_DIRECTORY_ENTRY_IMPORT, &DirectorySize )
    );

    if ( Descriptor == nullptr )
    {
        return;
    }

    const BOOLEAN Wide            = Pe::Is64BitImage( ImageBase );
    const BOOLEAN Native          = Pe::IsNativeImage( ImageBase );
    const ULONG   ThunkSize       = Wide != FALSE ? sizeof( IMAGE_THUNK_DATA64 ) : sizeof( IMAGE_THUNK_DATA32 );
    const ULONG   DescriptorCount = DirectorySize / sizeof( IMAGE_IMPORT_DESCRIPTOR );

    for (
        ULONG DescriptorIndex = 0; DescriptorIndex < DescriptorCount && Descriptor->Name != 0;
        DescriptorIndex++, Descriptor++
    )
    {
        const ULONG LookupRva =
            Descriptor->OriginalFirstThunk != 0 ? Descriptor->OriginalFirstThunk : Descriptor->FirstThunk;
        const PCSTR ModuleName = Pe::GetImageString( ImageBase, Descriptor->Name, Pe::MaximumRva );

        if ( ModuleName == nullptr )
        {
            continue;
        }

        for ( ULONG Index = 0;; Index++ )
        {
            const ULONG64 LookupOffset = LookupRva + static_cast< ULONG64 >( Index ) * ThunkSize;
            const ULONG64 SlotOffset   = Descriptor->FirstThunk + static_cast< ULONG64 >( Index ) * ThunkSize;

            if (
                LookupOffset > Pe::MaximumRva                                                             ||
                SlotOffset > Pe::MaximumRva                                                               ||
                Pe::IsRangeInImage( ImageBase, static_cast< ULONG >( LookupOffset ), ThunkSize ) == FALSE ||
                Pe::IsRangeInImage( ImageBase, static_cast< ULONG >( SlotOffset ), ThunkSize ) == FALSE
               )
            {
                break;
            }

            const PVOID Lookup          = Pe::RvaToAddress( ImageBase, static_cast< ULONG >( LookupOffset ) );
            ULONG64     Value           = 0;
            BOOLEAN     ImportByOrdinal = FALSE;

            if ( Wide != FALSE )
            {
                Value           = static_cast< PIMAGE_THUNK_DATA64 >( Lookup )->u1.AddressOfData;
                ImportByOrdinal = IMAGE_SNAP_BY_ORDINAL64( Value ) ? TRUE : FALSE;
            }
            else
            {
                Value           = static_cast< PIMAGE_THUNK_DATA32 >( Lookup )->u1.AddressOfData;
                ImportByOrdinal = IMAGE_SNAP_BY_ORDINAL32( static_cast< ULONG >( Value ) ) ? TRUE : FALSE;
            }

            if ( Value == 0 )
            {
                break;
            }

            ImportEntry Entry;

            Entry.ModuleName    = ModuleName;
            Entry.ProcedureName = nullptr;
            Entry.Ordinal       = 0;
            Entry.SlotRva       = static_cast< ULONG >( SlotOffset );
            Entry.Slot =
                Native != FALSE ? static_cast< PVOID* >( Pe::RvaToAddress( ImageBase, Entry.SlotRva ) ) : nullptr;

            if ( ImportByOrdinal != FALSE )
            {
                Entry.Ordinal = static_cast< ULONG >( Value & 0xFFFF );
            }
            else
            {
                const ULONG NameRva = static_cast< ULONG >( Value );

                if (
                    Value > Pe::MaximumRva                                                                 ||
                    Pe::IsRangeInImage( ImageBase, NameRva, sizeof( IMAGE_IMPORT_BY_NAME ) ) == FALSE      ||
                    Pe::GetImageString( ImageBase, NameRva + sizeof( USHORT ), Pe::MaximumRva ) == nullptr
                   )
                {
                    break;
                }

                const PIMAGE_IMPORT_BY_NAME ByName =
                    static_cast< PIMAGE_IMPORT_BY_NAME >( Pe::RvaToAddress( ImageBase, NameRva ) );

                Entry.ProcedureName = reinterpret_cast< PCSTR >( ByName->Name );
                Entry.Ordinal       = ByName->Hint;
            }

            if ( Callback( Entry, Context ) == FALSE )
            {
                return;
            }
        }
    }
}

PVOID*
Pe::FindImportSlot(
    _In_ PVOID ImageBase,
    _In_z_ PCSTR ModuleName,
    _In_z_ PCSTR ProcedureName
    ) noexcept
{
    ImportEntry Query;

    Query.ModuleName    = ModuleName;
    Query.ProcedureName = ProcedureName;
    Query.Ordinal       = 0;
    Query.Slot          = nullptr;

    Pe::EnumerateImports( ImageBase, MatchImport, &Query );

    return Query.Slot;
}

BOOLEAN
Pe::BindImports(
    _In_ PVOID ImageBase
    ) noexcept
{
    BOOLEAN Succeeded = TRUE;

    if ( Pe::IsNativeImage( ImageBase ) == FALSE )
    {
        return FALSE;
    }

    Pe::EnumerateImports( ImageBase, BindImport, &Succeeded );

    return Succeeded;
}
