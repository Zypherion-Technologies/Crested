#include "Pe/Exports.h"
#include "Crt/Memory/Memory.h"
#include "Crt/Text/String.h"
#include "Nt/Loader.h"
#include "Pe/Image.h"

static PIMAGE_EXPORT_DIRECTORY
GetExportDirectory(
    _In_ PVOID ImageBase,
    _Out_opt_ PULONG DirectoryEnd = nullptr
    ) noexcept
{
    ULONG                         Size = 0;
    const PIMAGE_EXPORT_DIRECTORY Exports =
        static_cast< PIMAGE_EXPORT_DIRECTORY >( Pe::GetDirectory( ImageBase, IMAGE_DIRECTORY_ENTRY_EXPORT, &Size ) );

    if ( DirectoryEnd != nullptr )
    {
        *DirectoryEnd = 0;
    }

    if (
        Exports == nullptr                                                                                       ||
        Size < sizeof( IMAGE_EXPORT_DIRECTORY )                                                                  ||
        Pe::IsRangeInImage( ImageBase, Exports->AddressOfFunctions, Exports->NumberOfFunctions * 4ULL ) == FALSE ||
        Pe::IsRangeInImage( ImageBase, Exports->AddressOfNames, Exports->NumberOfNames * 4ULL ) == FALSE         ||
        Pe::IsRangeInImage( ImageBase, Exports->AddressOfNameOrdinals, Exports->NumberOfNames * 2ULL ) == FALSE
       )
    {
        return nullptr;
    }

    if ( DirectoryEnd != nullptr )
    {
        *DirectoryEnd = Pe::GetDataDirectory( ImageBase, IMAGE_DIRECTORY_ENTRY_EXPORT )->VirtualAddress + Size;
    }

    return Exports;
}

static PCSTR
GetForwarder(
    _In_ PVOID ImageBase,
    _In_ ULONG Rva,
    _In_ ULONG DirectoryEnd
    ) noexcept
{
    if ( Rva == 0 || Pe::IsInDirectory( ImageBase, IMAGE_DIRECTORY_ENTRY_EXPORT, Rva ) == FALSE )
    {
        return nullptr;
    }

    return Pe::GetImageString( ImageBase, Rva, DirectoryEnd );
}

static BOOLEAN
FindNameIndex(
    _In_ PVOID ImageBase,
    _In_ PIMAGE_EXPORT_DIRECTORY Exports,
    _In_z_ PCSTR Name,
    _Out_ PULONG FunctionIndex
    ) noexcept
{
    const PULONG  Names = static_cast< PULONG >( Pe::RvaToAddress( ImageBase, Exports->AddressOfNames ) );
    const PUSHORT NameOrdinals =
        static_cast< PUSHORT >( Pe::RvaToAddress( ImageBase, Exports->AddressOfNameOrdinals ) );
    ULONG Low  = 0;
    ULONG High = Exports->NumberOfNames;

    *FunctionIndex = 0;

    while ( Low < High )
    {
        const ULONG Middle    = Low + ( High - Low ) / 2;
        const PCSTR Candidate = Pe::GetImageString( ImageBase, Names[ Middle ], Pe::MaximumRva );

        if ( Candidate == nullptr )
        {
            return FALSE;
        }

        const INT Comparison = strcmp( Name, Candidate );

        if ( Comparison == 0 )
        {
            *FunctionIndex = NameOrdinals[ Middle ];
            return TRUE;
        }

        if ( Comparison < 0 )
        {
            High = Middle;
        }
        else
        {
            Low = Middle + 1;
        }
    }

    return FALSE;
}

static ULONG
ParseOrdinal(
    _In_z_ PCSTR Text
    ) noexcept
{
    ULONG Ordinal = 0;

    for ( PCSTR Digit = Text; *Digit >= '0' && *Digit <= '9'; Digit++ )
    {
        Ordinal = Ordinal * 10 + static_cast< ULONG >( *Digit - '0' );
    }

    return Ordinal;
}

static PVOID
ResolveExport(
    _In_ PVOID ImageBase,
    _In_opt_z_ PCSTR Name,
    _In_ ULONG Ordinal
    ) noexcept
{
    CHAR ModuleName[ Nt::MaximumModuleNameLength ];

    for ( ULONG Depth = 0; Depth <= Pe::MaximumForwarderDepth; Depth++ )
    {
        ULONG                         DirectoryEnd  = 0;
        const PIMAGE_EXPORT_DIRECTORY Exports       = GetExportDirectory( ImageBase, &DirectoryEnd );
        ULONG                         FunctionIndex = 0;

        if ( Exports == nullptr )
        {
            return nullptr;
        }

        if ( Name != nullptr )
        {
            if ( FindNameIndex( ImageBase, Exports, Name, &FunctionIndex ) == FALSE )
            {
                return nullptr;
            }
        }
        else
        {
            if ( Ordinal < Exports->Base )
            {
                return nullptr;
            }

            FunctionIndex = Ordinal - Exports->Base;
        }

        if ( FunctionIndex >= Exports->NumberOfFunctions )
        {
            return nullptr;
        }

        const PULONG Functions = static_cast< PULONG >( Pe::RvaToAddress( ImageBase, Exports->AddressOfFunctions ) );
        const ULONG  Rva       = Functions[ FunctionIndex ];

        if ( Rva == 0 || Rva >= Pe::GetImageSize( ImageBase ) )
        {
            return nullptr;
        }

        if ( Pe::IsInDirectory( ImageBase, IMAGE_DIRECTORY_ENTRY_EXPORT, Rva ) == FALSE )
        {
            return Pe::RvaToAddress( ImageBase, Rva );
        }

        const PCSTR Forwarder = GetForwarder( ImageBase, Rva, DirectoryEnd );

        if ( Forwarder == nullptr )
        {
            return nullptr;
        }

        const PCSTR Separator = strrchr( Forwarder, '.' );

        if ( Separator == nullptr )
        {
            return nullptr;
        }

        const SIZE_T ModuleLength = static_cast< SIZE_T >( Separator - Forwarder );

        if ( ModuleLength == 0 || ModuleLength >= Nt::MaximumModuleNameLength )
        {
            return nullptr;
        }

        memcpy( ModuleName, Forwarder, ModuleLength );
        ModuleName[ ModuleLength ] = '\0';

        ImageBase = Nt::FindModule( ModuleName, ImageBase );

        if ( ImageBase == nullptr )
        {
            return nullptr;
        }

        if ( Separator[ 1 ] == '#' )
        {
            Name    = nullptr;
            Ordinal = ParseOrdinal( Separator + 2 );
        }
        else
        {
            Name = Separator + 1;
        }
    }

    return nullptr;
}

static ULONG
FindFunctionRva(
    _In_ PVOID ImageBase,
    _In_opt_z_ PCSTR Name,
    _In_ ULONG Ordinal,
    _Out_opt_ PCSTR* Forwarder
    ) noexcept
{
    ULONG                         DirectoryEnd  = 0;
    const PIMAGE_EXPORT_DIRECTORY Exports       = GetExportDirectory( ImageBase, &DirectoryEnd );
    ULONG                         FunctionIndex = 0;

    if ( Forwarder != nullptr )
    {
        *Forwarder = nullptr;
    }

    if ( Exports == nullptr )
    {
        return 0;
    }

    if ( Name != nullptr )
    {
        if ( FindNameIndex( ImageBase, Exports, Name, &FunctionIndex ) == FALSE )
        {
            return 0;
        }
    }
    else
    {
        if ( Ordinal < Exports->Base )
        {
            return 0;
        }

        FunctionIndex = Ordinal - Exports->Base;
    }

    if ( FunctionIndex >= Exports->NumberOfFunctions )
    {
        return 0;
    }

    const PULONG Functions = static_cast< PULONG >( Pe::RvaToAddress( ImageBase, Exports->AddressOfFunctions ) );
    const ULONG  Rva       = Functions[ FunctionIndex ];

    if ( Rva >= Pe::GetImageSize( ImageBase ) )
    {
        return 0;
    }

    if ( Forwarder != nullptr )
    {
        *Forwarder = GetForwarder( ImageBase, Rva, DirectoryEnd );
    }

    return Rva;
}

ULONG
Pe::FindExportRva(
    _In_ PVOID ImageBase,
    _In_z_ PCSTR Name,
    _Out_opt_ PCSTR* Forwarder
    ) noexcept
{
    return FindFunctionRva( ImageBase, Name, 0, Forwarder );
}

ULONG
Pe::FindExportRvaByOrdinal(
    _In_ PVOID ImageBase,
    _In_ ULONG Ordinal,
    _Out_opt_ PCSTR* Forwarder
    ) noexcept
{
    return FindFunctionRva( ImageBase, nullptr, Ordinal, Forwarder );
}

PVOID
Pe::FindExport(
    _In_ PVOID ImageBase,
    _In_z_ PCSTR Name
    ) noexcept
{
    return ResolveExport( ImageBase, Name, 0 );
}

PVOID
Pe::FindExportByOrdinal(
    _In_ PVOID ImageBase,
    _In_ ULONG Ordinal
    ) noexcept
{
    return ResolveExport( ImageBase, nullptr, Ordinal );
}

VOID
Pe::EnumerateExports(
    _In_ PVOID ImageBase,
    _In_ ExportCallback Callback,
    _In_opt_ PVOID Context
    ) noexcept
{
    ULONG                         DirectoryEnd = 0;
    const PIMAGE_EXPORT_DIRECTORY Exports      = GetExportDirectory( ImageBase, &DirectoryEnd );

    if ( Exports == nullptr )
    {
        return;
    }

    const PULONG  Names = static_cast< PULONG >( Pe::RvaToAddress( ImageBase, Exports->AddressOfNames ) );
    const PUSHORT NameOrdinals =
        static_cast< PUSHORT >( Pe::RvaToAddress( ImageBase, Exports->AddressOfNameOrdinals ) );
    const PULONG Functions = static_cast< PULONG >( Pe::RvaToAddress( ImageBase, Exports->AddressOfFunctions ) );

    for ( ULONG Index = 0; Index < Exports->NumberOfNames; Index++ )
    {
        const ULONG FunctionIndex = NameOrdinals[ Index ];
        const ULONG Rva           = FunctionIndex < Exports->NumberOfFunctions ? Functions[ FunctionIndex ] : 0;
        const PCSTR Name          = Pe::GetImageString( ImageBase, Names[ Index ], Pe::MaximumRva );
        const PCSTR Forwarder     = GetForwarder( ImageBase, Rva, DirectoryEnd );

        if ( Name == nullptr )
        {
            continue;
        }

        if ( Callback( Name, FunctionIndex + Exports->Base, Forwarder, Context ) == FALSE )
        {
            break;
        }
    }
}

PVOID
Pe::ResolveProcedure(
    _In_z_ PCWSTR ModuleName,
    _In_z_ PCSTR ProcedureName
    ) noexcept
{
    PVOID ImageBase = Nt::FindModule( ModuleName );

    return ImageBase != nullptr ? Pe::FindExport( ImageBase, ProcedureName ) : nullptr;
}
