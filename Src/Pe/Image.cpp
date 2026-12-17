#include "Pe/Image.h"
#include "Crt/Memory/Memory.h"

static PIMAGE_NT_HEADERS32
LocateNtHeaders(
    _In_opt_ PVOID ImageBase
    ) noexcept
{
    if ( ImageBase == nullptr )
    {
        return nullptr;
    }

    constexpr LONG MaximumHeaderOffset = 0x1000 - static_cast< LONG >( sizeof( IMAGE_NT_HEADERS64 ) );

    const PIMAGE_DOS_HEADER DosHeader = static_cast< PIMAGE_DOS_HEADER >( ImageBase );

    if (
        DosHeader->e_magic != IMAGE_DOS_SIGNATURE ||
        DosHeader->e_lfanew <= 0                  ||
        DosHeader->e_lfanew > MaximumHeaderOffset
       )
    {
        return nullptr;
    }

    const PIMAGE_NT_HEADERS32 NtHeaders =
        reinterpret_cast< PIMAGE_NT_HEADERS32 >( static_cast< PUCHAR >( ImageBase ) + DosHeader->e_lfanew );

    if ( NtHeaders->Signature != IMAGE_NT_SIGNATURE )
    {
        return nullptr;
    }

    const USHORT Magic = NtHeaders->OptionalHeader.Magic;

    if ( Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC && Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC )
    {
        return nullptr;
    }

    const ULONG HeaderEnd =
        static_cast< ULONG >( DosHeader->e_lfanew ) +
        ( Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC ? sizeof( IMAGE_NT_HEADERS64 ) : sizeof( IMAGE_NT_HEADERS32 ) );
    const ULONG ImageSize = Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC
                                ? reinterpret_cast< PIMAGE_NT_HEADERS64 >( NtHeaders )->OptionalHeader.SizeOfImage
                                : NtHeaders->OptionalHeader.SizeOfImage;

    if ( ImageSize < HeaderEnd )
    {
        return nullptr;
    }

    return NtHeaders;
}

PIMAGE_FILE_HEADER
Pe::GetFileHeader(
    _In_opt_ PVOID ImageBase
    ) noexcept
{
    const PIMAGE_NT_HEADERS32 NtHeaders = LocateNtHeaders( ImageBase );

    return NtHeaders != nullptr ? &NtHeaders->FileHeader : nullptr;
}

BOOLEAN
Pe::Is64BitImage(
    _In_ PVOID ImageBase
    ) noexcept
{
    const PIMAGE_NT_HEADERS32 NtHeaders = LocateNtHeaders( ImageBase );

    return NtHeaders != nullptr && NtHeaders->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC ? TRUE : FALSE;
}

BOOLEAN
Pe::IsNativeImage(
    _In_ PVOID ImageBase
    ) noexcept
{
    return Pe::GetNtHeaders( ImageBase ) != nullptr ? TRUE : FALSE;
}

PIMAGE_NT_HEADERS32
Pe::GetNtHeaders32(
    _In_opt_ PVOID ImageBase
    ) noexcept
{
    const PIMAGE_NT_HEADERS32 NtHeaders = LocateNtHeaders( ImageBase );

    return NtHeaders != nullptr && NtHeaders->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC ? NtHeaders
                                                                                                    : nullptr;
}

PIMAGE_NT_HEADERS64
Pe::GetNtHeaders64(
    _In_opt_ PVOID ImageBase
    ) noexcept
{
    const PIMAGE_NT_HEADERS32 NtHeaders = LocateNtHeaders( ImageBase );

    if ( NtHeaders == nullptr || NtHeaders->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC )
    {
        return nullptr;
    }

    return reinterpret_cast< PIMAGE_NT_HEADERS64 >( NtHeaders );
}

PIMAGE_NT_HEADERS
Pe::GetNtHeaders(
    _In_opt_ PVOID ImageBase
    ) noexcept
{
#if defined( CRT_ARCH_X64 )
    return Pe::GetNtHeaders64( ImageBase );
#else
    return Pe::GetNtHeaders32( ImageBase );
#endif
}

PVOID
Pe::RvaToAddress(
    _In_ PVOID ImageBase,
    _In_ ULONG Rva
    ) noexcept
{
    return static_cast< PUCHAR >( ImageBase ) + Rva;
}

PIMAGE_DATA_DIRECTORY
Pe::GetDataDirectory(
    _In_ PVOID ImageBase,
    _In_ ULONG Index
    ) noexcept
{
    if ( Index >= IMAGE_NUMBEROF_DIRECTORY_ENTRIES )
    {
        return nullptr;
    }

    if ( const PIMAGE_NT_HEADERS64 NtHeaders = Pe::GetNtHeaders64( ImageBase ); NtHeaders != nullptr )
    {
        return Index < NtHeaders->OptionalHeader.NumberOfRvaAndSizes ? &NtHeaders->OptionalHeader.DataDirectory[ Index ]
                                                                     : nullptr;
    }

    if ( const PIMAGE_NT_HEADERS32 NtHeaders = Pe::GetNtHeaders32( ImageBase ); NtHeaders != nullptr )
    {
        return Index < NtHeaders->OptionalHeader.NumberOfRvaAndSizes ? &NtHeaders->OptionalHeader.DataDirectory[ Index ]
                                                                     : nullptr;
    }

    return nullptr;
}

PVOID
Pe::GetDirectory(
    _In_ PVOID ImageBase,
    _In_ ULONG Index,
    _Out_opt_ PULONG Size
    ) noexcept
{
    if ( Size != nullptr )
    {
        *Size = 0;
    }

    const PIMAGE_DATA_DIRECTORY Directory = Pe::GetDataDirectory( ImageBase, Index );

    if (
        Directory == nullptr                                                                 ||
        Directory->VirtualAddress == 0                                                       ||
        Directory->Size == 0                                                                 ||
        Pe::IsRangeInImage( ImageBase, Directory->VirtualAddress, Directory->Size ) == FALSE
       )
    {
        return nullptr;
    }

    if ( Size != nullptr )
    {
        *Size = Directory->Size;
    }

    return Pe::RvaToAddress( ImageBase, Directory->VirtualAddress );
}

BOOLEAN
Pe::IsInDirectory(
    _In_ PVOID ImageBase,
    _In_ ULONG Index,
    _In_ ULONG Rva
    ) noexcept
{
    const PIMAGE_DATA_DIRECTORY Directory = Pe::GetDataDirectory( ImageBase, Index );

    if ( Directory == nullptr )
    {
        return FALSE;
    }

    return Rva - Directory->VirtualAddress < Directory->Size ? TRUE : FALSE;
}

ULONG
Pe::GetImageSize(
    _In_opt_ PVOID ImageBase
    ) noexcept
{
    const PIMAGE_NT_HEADERS32 NtHeaders = LocateNtHeaders( ImageBase );

    if ( NtHeaders == nullptr )
    {
        return 0;
    }

    if ( NtHeaders->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC )
    {
        return reinterpret_cast< PIMAGE_NT_HEADERS64 >( NtHeaders )->OptionalHeader.SizeOfImage;
    }

    return NtHeaders->OptionalHeader.SizeOfImage;
}

BOOLEAN
Pe::IsRangeInImage(
    _In_ PVOID ImageBase,
    _In_ ULONG Rva,
    _In_ ULONG64 Size
    ) noexcept
{
    const ULONG ImageSize = Pe::GetImageSize( ImageBase );

    return ImageSize != 0 && Rva <= ImageSize && Size <= ImageSize - Rva ? TRUE : FALSE;
}

PCSTR
Pe::GetImageString(
    _In_ PVOID ImageBase,
    _In_ ULONG Rva,
    _In_ ULONG EndRva
    ) noexcept
{
    const ULONG ImageSize = Pe::GetImageSize( ImageBase );
    const ULONG End       = EndRva < ImageSize ? EndRva : ImageSize;

    if ( Rva >= End )
    {
        return nullptr;
    }

    const PCSTR String = static_cast< PCSTR >( Pe::RvaToAddress( ImageBase, Rva ) );

    return memchr( String, 0, End - Rva ) != nullptr ? String : nullptr;
}

PVOID
Pe::GetCurrentImageBase(
    VOID
    ) noexcept
{
    return &__ImageBase;
}
