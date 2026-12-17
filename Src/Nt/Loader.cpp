#include "Nt/Loader.h"
#include "Crt/Memory/Heap.h"
#include "Crt/Text/String.h"

#if defined( CRT_KERNEL_MODE )
#include <aux_klib.h>
#else
#include "Nt/ApiSet.h"
#endif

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
MatchesName(
    _In_ const UNICODE_STRING& BaseName,
    _In_z_ PCWSTR Name
    ) noexcept
{
    const SIZE_T NameLength     = wcslen( Name );
    SIZE_T       BaseNameLength = BaseName.Length / sizeof( WCHAR );

    if ( wcschr( Name, L'.' ) == nullptr )
    {
        for ( SIZE_T Index = BaseNameLength; Index != 0; Index-- )
        {
            if ( BaseName.Buffer[ Index - 1 ] == L'.' )
            {
                BaseNameLength = Index - 1;
                break;
            }
        }
    }

    if ( BaseNameLength != NameLength )
    {
        return FALSE;
    }

    for ( SIZE_T Index = 0; Index < NameLength; Index++ )
    {
        if ( FoldCase( BaseName.Buffer[ Index ] ) != FoldCase( Name[ Index ] ) )
        {
            return FALSE;
        }
    }

    return TRUE;
}

static BOOLEAN
WidenName(
    _In_z_ PCSTR Source,
    _Out_writes_( Nt::MaximumModuleNameLength ) PWSTR Destination
    ) noexcept
{
    SIZE_T Length = 0;

    while ( Source[ Length ] != '\0' )
    {
        if ( Length + 1 >= Nt::MaximumModuleNameLength )
        {
            Destination[ 0 ] = L'\0';
            return FALSE;
        }

        Destination[ Length ] = static_cast< WCHAR >( static_cast< UCHAR >( Source[ Length ] ) );
        Length++;
    }

    Destination[ Length ] = L'\0';

    return TRUE;
}

#if defined( CRT_KERNEL_MODE )

static PVOID
FindKernelModule(
    _In_z_ PCWSTR Name
    ) noexcept
{
    static volatile LONG Initialized;

    if ( KeGetCurrentIrql() != PASSIVE_LEVEL )
    {
        return nullptr;
    }

    if ( Initialized == 0 )
    {
        if ( !NT_SUCCESS( AuxKlibInitialize() ) )
        {
            return nullptr;
        }

        InterlockedExchange( &Initialized, 1 );
    }

    for ( ULONG Attempt = 0; Attempt < 4; Attempt++ )
    {
        ULONG BufferSize = 0;

        if (
            !NT_SUCCESS( AuxKlibQueryModuleInformation( &BufferSize, sizeof( AUX_MODULE_EXTENDED_INFO ), nullptr ) ) ||
            BufferSize == 0
           )
        {
            return nullptr;
        }

        PAUX_MODULE_EXTENDED_INFO Modules = static_cast< PAUX_MODULE_EXTENDED_INFO >( malloc( BufferSize ) );

        if ( Modules == nullptr )
        {
            return nullptr;
        }

        const NTSTATUS Status =
            AuxKlibQueryModuleInformation( &BufferSize, sizeof( AUX_MODULE_EXTENDED_INFO ), Modules );

        if ( Status == STATUS_BUFFER_TOO_SMALL )
        {
            free( Modules );
            continue;
        }

        PVOID Found = nullptr;

        for (
            ULONG Index = 0; NT_SUCCESS( Status ) && Index < BufferSize / sizeof( AUX_MODULE_EXTENDED_INFO ); Index++
        )
        {
            WCHAR          FileName[ Nt::MaximumModuleNameLength ];
            UNICODE_STRING BaseName;
            const PCSTR    NarrowName =
                reinterpret_cast< PCSTR >( Modules[ Index ].FullPathName ) + Modules[ Index ].FileNameOffset;

            if ( WidenName( NarrowName, FileName ) == FALSE )
            {
                continue;
            }

            BaseName.Buffer        = FileName;
            BaseName.Length        = static_cast< USHORT >( wcslen( FileName ) * sizeof( WCHAR ) );
            BaseName.MaximumLength = BaseName.Length;

            if ( MatchesName( BaseName, Name ) != FALSE )
            {
                Found = Modules[ Index ].BasicInfo.ImageBase;
                break;
            }
        }

        free( Modules );

        return Found;
    }

    return nullptr;
}

#else

static BOOLEAN
CopyName(
    _In_reads_( Length ) PCWSTR Source,
    _In_ SIZE_T Length,
    _Out_writes_( Nt::MaximumModuleNameLength ) PWSTR Destination
    ) noexcept
{
    if ( Length >= Nt::MaximumModuleNameLength )
    {
        Destination[ 0 ] = L'\0';
        return FALSE;
    }

    for ( SIZE_T Index = 0; Index < Length; Index++ )
    {
        Destination[ Index ] = Source[ Index ];
    }

    Destination[ Length ] = L'\0';

    return TRUE;
}

static VOID
LockLoader(
    VOID
    ) noexcept
{
    EnterCriticalSection( Nt::CurrentProcessEnvironmentBlock()->LoaderLock );
}

static VOID
UnlockLoader(
    VOID
    ) noexcept
{
    LeaveCriticalSection( Nt::CurrentProcessEnvironmentBlock()->LoaderLock );
}

VOID
Nt::EnumerateModules(
    _In_ ModuleCallback Callback,
    _In_opt_ PVOID Context
    ) noexcept
{
    PLIST_ENTRY Head = &Nt::CurrentPeb()->Ldr->InMemoryOrderModuleList;

    LockLoader();

    for ( PLIST_ENTRY Link = Head->Flink; Link != Head; Link = Link->Flink )
    {
        PLDR_DATA_TABLE_ENTRY Entry = CONTAINING_RECORD( Link, LDR_DATA_TABLE_ENTRY, InMemoryOrderLinks );

        if ( Callback( Entry, Context ) == FALSE )
        {
            break;
        }
    }

    UnlockLoader();
}

UNICODE_STRING
Nt::GetBaseName(
    _In_ PLDR_DATA_TABLE_ENTRY Entry
    ) noexcept
{
    UNICODE_STRING BaseName = Entry->FullDllName;
    const USHORT   Length   = BaseName.Length / sizeof( WCHAR );

    for ( USHORT Index = Length; Index != 0; Index-- )
    {
        const WCHAR Character = Entry->FullDllName.Buffer[ Index - 1 ];

        if ( Character == L'\\' || Character == L'/' )
        {
            BaseName.Buffer        = Entry->FullDllName.Buffer + Index;
            BaseName.Length        = static_cast< USHORT >( ( Length - Index ) * sizeof( WCHAR ) );
            BaseName.MaximumLength = BaseName.Length;
            break;
        }
    }

    return BaseName;
}

PLDR_DATA_TABLE_ENTRY
Nt::FindModuleEntry(
    _In_z_ PCWSTR Name
    ) noexcept
{
    PLIST_ENTRY           Head  = &Nt::CurrentPeb()->Ldr->InMemoryOrderModuleList;
    PLDR_DATA_TABLE_ENTRY Found = nullptr;

    LockLoader();

    for ( PLIST_ENTRY Link = Head->Flink; Link != Head; Link = Link->Flink )
    {
        PLDR_DATA_TABLE_ENTRY Entry = CONTAINING_RECORD( Link, LDR_DATA_TABLE_ENTRY, InMemoryOrderLinks );

        if ( Entry->DllBase != nullptr && MatchesName( Nt::GetBaseName( Entry ), Name ) != FALSE )
        {
            Found = Entry;
            break;
        }
    }

    UnlockLoader();

    return Found;
}

static PVOID
FindModuleWithParent(
    _In_z_ PCWSTR Name,
    _In_opt_z_ PCWSTR ParentName
    ) noexcept
{
    if ( Nt::IsApiSetName( Name ) != FALSE )
    {
        UNICODE_STRING Host;
        WCHAR          HostName[ Nt::MaximumModuleNameLength ];

        if (
            Nt::ResolveApiSet( Name, ParentName, &Host ) == FALSE                     ||
            CopyName( Host.Buffer, Host.Length / sizeof( WCHAR ), HostName ) == FALSE
           )
        {
            return nullptr;
        }

        PLDR_DATA_TABLE_ENTRY Entry = Nt::FindModuleEntry( HostName );

        return Entry != nullptr ? Entry->DllBase : nullptr;
    }

    PLDR_DATA_TABLE_ENTRY Entry = Nt::FindModuleEntry( Name );

    return Entry != nullptr ? Entry->DllBase : nullptr;
}

PLDR_DATA_TABLE_ENTRY
Nt::FindModuleEntryByBase(
    _In_ PVOID ImageBase
    ) noexcept
{
    PLIST_ENTRY           Head  = &Nt::CurrentPeb()->Ldr->InMemoryOrderModuleList;
    PLDR_DATA_TABLE_ENTRY Found = nullptr;

    LockLoader();

    for ( PLIST_ENTRY Link = Head->Flink; Link != Head; Link = Link->Flink )
    {
        PLDR_DATA_TABLE_ENTRY Entry = CONTAINING_RECORD( Link, LDR_DATA_TABLE_ENTRY, InMemoryOrderLinks );

        if ( Entry->DllBase == ImageBase )
        {
            Found = Entry;
            break;
        }
    }

    UnlockLoader();

    return Found;
}

PVOID
Nt::GetProcessImageBase(
    VOID
    ) noexcept
{
    PLIST_ENTRY First = Nt::CurrentPeb()->Ldr->InMemoryOrderModuleList.Flink;

    return CONTAINING_RECORD( First, LDR_DATA_TABLE_ENTRY, InMemoryOrderLinks )->DllBase;
}

#endif

PVOID
Nt::FindModule(
    _In_z_ PCWSTR Name
    ) noexcept
{
#if defined( CRT_KERNEL_MODE )
    return FindKernelModule( Name );
#else
    return FindModuleWithParent( Name, nullptr );
#endif
}

PVOID
Nt::FindModule(
    _In_z_ PCSTR Name
    ) noexcept
{
    return Nt::FindModule( Name, nullptr );
}

PVOID
Nt::FindModule(
    _In_z_ PCSTR Name,
    _In_opt_ PVOID ParentImageBase
    ) noexcept
{
    WCHAR WideName[ MaximumModuleNameLength ];

    if ( WidenName( Name, WideName ) == FALSE )
    {
        return nullptr;
    }

#if defined( CRT_KERNEL_MODE )
    UNREFERENCED_PARAMETER( ParentImageBase );

    return FindKernelModule( WideName );
#else
    WCHAR                 ParentName[ MaximumModuleNameLength ];
    PLDR_DATA_TABLE_ENTRY Parent = ParentImageBase != nullptr ? Nt::FindModuleEntryByBase( ParentImageBase ) : nullptr;

    if ( Parent != nullptr )
    {
        const UNICODE_STRING ParentBaseName = Nt::GetBaseName( Parent );

        if ( CopyName( ParentBaseName.Buffer, ParentBaseName.Length / sizeof( WCHAR ), ParentName ) != FALSE )
        {
            return FindModuleWithParent( WideName, ParentName );
        }
    }

    return FindModuleWithParent( WideName, nullptr );
#endif
}
