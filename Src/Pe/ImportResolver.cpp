#include "Pe/ImportResolver.h"
#include "Nt/Loader.h"
#include "Pe/Exports.h"
#include "Pe/Image.h"

#if defined( CRT_ABI_MSVC ) && defined( CRT_ARCH_X64 ) && defined( CRT_USER_MODE )

#pragma section( ".slots$a", read, write )
#pragma section( ".slots$z", read, write )

__declspec( allocate( ".slots$a" ) ) static PVOID SlotsBegin[] = { nullptr };
__declspec( allocate( ".slots$z" ) ) static PVOID SlotsEnd[]   = { nullptr };

extern "C"
{
    extern IMAGE_DOS_HEADER __ImageBase;

    extern PVOID __imp_EnterCriticalSection;
    extern PVOID __imp_LeaveCriticalSection;
}

static VOID
__cdecl
MissingImport(
    VOID
    )
{
    CRT_FAST_FAIL( FAST_FAIL_FATAL_APP_EXIT );
}

static BOOLEAN
IsSameName(
    _In_ const UNICODE_STRING& Name,
    _In_z_ PCWSTR Expected
    )
{
    const SIZE_T Length = Name.Length / sizeof( WCHAR );
    SIZE_T       Index  = 0;

    for ( ; Index < Length && Expected[ Index ] != L'\0'; Index++ )
    {
        WCHAR Character = Name.Buffer[ Index ];

        if ( Character >= L'A' && Character <= L'Z' )
        {
            Character = static_cast< WCHAR >( Character + ( L'a' - L'A' ) );
        }

        if ( Character != Expected[ Index ] )
        {
            return FALSE;
        }
    }

    return Index == Length && Expected[ Index ] == L'\0' ? TRUE : FALSE;
}

static PVOID
FindModuleAtStartup(
    _In_z_ PCWSTR Name
    )
{
    PLIST_ENTRY Head = &Nt::CurrentPeb()->Ldr->InMemoryOrderModuleList;

    for ( PLIST_ENTRY Link = Head->Flink; Link != Head; Link = Link->Flink )
    {
        PLDR_DATA_TABLE_ENTRY Entry = CONTAINING_RECORD( Link, LDR_DATA_TABLE_ENTRY, InMemoryOrderLinks );

        if ( Entry->DllBase != nullptr && IsSameName( Nt::GetBaseName( Entry ), Name ) != FALSE )
        {
            return Entry->DllBase;
        }
    }

    return nullptr;
}

VOID __cdecl Pe::ResolveImportSlots(
    VOID
)
{
    static BOOLEAN Resolved;

    if ( Resolved != FALSE )
    {
        return;
    }

    Resolved = TRUE;

    const PVOID Ntdll = FindModuleAtStartup( L"ntdll.dll" );

    if ( Ntdll == nullptr )
    {
        CRT_FAST_FAIL( FAST_FAIL_FATAL_APP_EXIT );
    }

    const PVOID Enter = Pe::FindExport( Ntdll, "RtlEnterCriticalSection" );
    const PVOID Leave = Pe::FindExport( Ntdll, "RtlLeaveCriticalSection" );

    if ( Enter == nullptr || Leave == nullptr )
    {
        CRT_FAST_FAIL( FAST_FAIL_FATAL_APP_EXIT );
    }

    __imp_EnterCriticalSection = Enter;
    __imp_LeaveCriticalSection = Leave;

    const PVOID Kernel32 = Nt::FindModule( L"kernel32.dll" );

    const PIMAGE_NT_HEADERS Headers = Pe::GetNtHeaders( &__ImageBase );

    if ( Headers == nullptr )
    {
        CRT_FAST_FAIL( FAST_FAIL_FATAL_APP_EXIT );
    }

    const ULONG_PTR ImageStart = reinterpret_cast< ULONG_PTR >( &__ImageBase );
    const ULONG_PTR ImageEnd   = ImageStart + Headers->OptionalHeader.SizeOfImage;

    for ( PVOID* Slot = SlotsBegin + 1; Slot < SlotsEnd; Slot++ )
    {
        const ULONG_PTR Value = reinterpret_cast< ULONG_PTR >( *Slot );

        if ( Value < ImageStart || Value >= ImageEnd )
        {
            continue;
        }

        const PCSTR Name    = reinterpret_cast< PCSTR >( Value );
        PVOID       Address = Kernel32 != nullptr ? Pe::FindExport( Kernel32, Name ) : nullptr;

        if ( Address == nullptr )
        {
            Address = Pe::FindExport( Ntdll, Name );
        }

        *Slot = Address != nullptr ? Address : reinterpret_cast< PVOID >( &MissingImport );
    }
}

#endif
