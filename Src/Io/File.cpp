#include "Io/File.h"
#include "Std/Core/Utility.h"

static constexpr ULONG DirectoryBufferSize = 16 * 1024;
static constexpr ULONG ShareAll            = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;

[[nodiscard]]
static NTSTATUS
OpenHandle(
    _In_z_ PCWSTR Path,
    _In_ ACCESS_MASK Access,
    _In_ ULONG ShareAccess,
    _In_ ULONG Disposition,
    _In_ ULONG Options,
    _Out_ PHANDLE Handle,
    _Out_opt_ PULONG_PTR Result
    ) noexcept
{
    UNICODE_STRING    Name;
    OBJECT_ATTRIBUTES Attributes;
    IO_STATUS_BLOCK   IoStatus = {};

    *Handle = nullptr;

    NTSTATUS Status = Io::Native::InitializeName( Name, Path );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Io::Native::InitializeAttributes( Attributes, Name, nullptr );

    Status = Io::Native::CreateOrOpenFile(
        Handle,
        Access | SYNCHRONIZE,
        Attributes,
        IoStatus,
        FILE_ATTRIBUTE_NORMAL,
        ShareAccess,
        Disposition,
        Options | Io::Native::OptionSynchronousIoNonAlert
    );

    if ( Result != nullptr )
    {
        *Result = Io::Succeeded( Status ) ? IoStatus.Information : 0;
    }

    return Status;
}

[[nodiscard]]
static NTSTATUS
MarkForDeletion(
    _In_ HANDLE Handle
    ) noexcept
{
    Io::Native::FileDispositionInformation Disposition = {};
    IO_STATUS_BLOCK                        IoStatus    = {};

    Disposition.Delete = TRUE;

    return Io::Native::SetInformationFile(
        Handle,
        IoStatus,
        &Disposition,
        sizeof( Disposition ),
        Io::Native::FileDispositionInformationClass
    );
}

[[nodiscard]]
static NTSTATUS
QueryHandleInformation(
    _In_ HANDLE Handle,
    _Out_ Io::FileInformation* Information
    ) noexcept
{
    Io::Native::FileBasicInformation    Basic    = {};
    Io::Native::FileStandardInformation Standard = {};
    IO_STATUS_BLOCK                     IoStatus = {};

    *Information = {};

    NTSTATUS Status = Io::Native::QueryInformationFile(
        Handle,
        IoStatus,
        &Basic,
        sizeof( Basic ),
        Io::Native::FileBasicInformationClass
    );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Status = Io::Native::QueryInformationFile(
        Handle,
        IoStatus,
        &Standard,
        sizeof( Standard ),
        Io::Native::FileStandardInformationClass
    );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Information->Size           = static_cast< ULONG64 >( Standard.EndOfFile.QuadPart );
    Information->AllocationSize = static_cast< ULONG64 >( Standard.AllocationSize.QuadPart );
    Information->CreationTime   = Basic.CreationTime.QuadPart;
    Information->LastWriteTime  = Basic.LastWriteTime.QuadPart;
    Information->Attributes     = Basic.FileAttributes;
    Information->Directory      = Standard.Directory;

    return Io::StatusSuccess;
}

[[nodiscard]]
static BOOLEAN
IsDotEntry(
    _In_reads_( Length ) const WCHAR* Name,
    _In_ ULONG Length
    ) noexcept
{
    return ( Length == 1 && Name[ 0 ] == L'.' ) || ( Length == 2 && Name[ 0 ] == L'.' && Name[ 1 ] == L'.' ) ? TRUE
                                                                                                             : FALSE;
}

Io::File::File(
    _Inout_ File&& Other
    ) noexcept :
    Handle( Std::Exchange( Other.Handle, nullptr ) )
{
}

Io::File&
Io::File::operator=(
    _Inout_ File&& Other
    ) noexcept
{
    if ( this != &Other )
    {
        Close();
        Handle = Std::Exchange( Other.Handle, nullptr );
    }

    return *this;
}

Io::File::~File(
    VOID
    )
{
    Close();
}

NTSTATUS
Io::File::Open(
    _In_z_ PCWSTR Path,
    _In_ FileAccess Access,
    _In_ FileMode Mode
    ) noexcept
{
    static constexpr ULONG Dispositions[] = {
        Io::Native::DispositionOpen,
        Io::Native::DispositionCreate,
        Io::Native::DispositionOverwriteIf,
        Io::Native::DispositionOpenIf,
        Io::Native::DispositionOverwrite,
    };

    ACCESS_MASK DesiredAccess = 0;

    switch ( Access )
    {
        case FileAccess::Read:
            DesiredAccess = FILE_GENERIC_READ;
            break;
        case FileAccess::Write:
            DesiredAccess = FILE_GENERIC_WRITE;
            break;
        case FileAccess::ReadWrite:
            DesiredAccess = FILE_GENERIC_READ | FILE_GENERIC_WRITE;
            break;
        default:
            return Io::StatusInvalidParameter;
    }

    const ULONG ModeIndex = static_cast< ULONG >( Mode );

    if ( ModeIndex >= ARRAYSIZE( Dispositions ) )
    {
        return Io::StatusInvalidParameter;
    }

    Close();

    return OpenHandle(
        Path,
        DesiredAccess,
        FILE_SHARE_READ | FILE_SHARE_DELETE,
        Dispositions[ ModeIndex ],
        Io::Native::OptionNonDirectoryFile,
        &Handle,
        nullptr
    );
}

VOID
Io::File::Close(
    VOID
    ) noexcept
{
    if ( Handle != nullptr )
    {
        Io::Native::Close( Handle );
        Handle = nullptr;
    }
}

BOOLEAN
Io::File::IsOpen(
    VOID
    ) const noexcept
{
    return Handle != nullptr ? TRUE : FALSE;
}

HANDLE
Io::File::NativeHandle(
    VOID
    ) const noexcept
{
    return Handle;
}

NTSTATUS
Io::File::Transfer(
    _In_ BOOLEAN Writing,
    _In_opt_ PLARGE_INTEGER Offset,
    _Inout_updates_bytes_( Size ) PVOID Buffer,
    _In_ ULONG Size,
    _Out_opt_ PULONG Transferred
    ) noexcept
{
    IO_STATUS_BLOCK IoStatus = {};
    NTSTATUS        Status   = Io::StatusInvalidHandle;

    if ( Transferred != nullptr )
    {
        *Transferred = 0;
    }

    if ( Handle == nullptr )
    {
        return Status;
    }

    if ( Writing != FALSE )
    {
        Status = Io::Native::WriteFile( Handle, IoStatus, Buffer, Size, Offset );
    }
    else
    {
        Status = Io::Native::ReadFile( Handle, IoStatus, Buffer, Size, Offset );

        if ( Status == Io::StatusEndOfFile )
        {
            Status               = Io::StatusSuccess;
            IoStatus.Information = 0;
        }
    }

    if ( Transferred != nullptr && Io::Succeeded( Status ) )
    {
        *Transferred = static_cast< ULONG >( IoStatus.Information );
    }

    return Status;
}

NTSTATUS
Io::File::Read(
    _Out_writes_bytes_to_( Size, *BytesRead ) PVOID Buffer,
    _In_ ULONG Size,
    _Out_ PULONG BytesRead
    ) noexcept
{
    return Transfer( FALSE, nullptr, Buffer, Size, BytesRead );
}

NTSTATUS
Io::File::ReadAt(
    _In_ ULONG64 Offset,
    _Out_writes_bytes_to_( Size, *BytesRead ) PVOID Buffer,
    _In_ ULONG Size,
    _Out_ PULONG BytesRead
    ) noexcept
{
    LARGE_INTEGER Position;

    *BytesRead = 0;

    if ( Offset > static_cast< ULONG64 >( MAXLONGLONG ) )
    {
        return Io::StatusInvalidParameter;
    }

    Position.QuadPart = static_cast< LONGLONG >( Offset );

    return Transfer( FALSE, &Position, Buffer, Size, BytesRead );
}

NTSTATUS
Io::File::Write(
    _In_reads_bytes_( Size ) const VOID* Buffer,
    _In_ ULONG Size,
    _Out_opt_ PULONG BytesWritten
    ) noexcept
{
    return Transfer( TRUE, nullptr, const_cast< PVOID >( Buffer ), Size, BytesWritten );
}

NTSTATUS
Io::File::WriteAt(
    _In_ ULONG64 Offset,
    _In_reads_bytes_( Size ) const VOID* Buffer,
    _In_ ULONG Size,
    _Out_opt_ PULONG BytesWritten
    ) noexcept
{
    LARGE_INTEGER Position;

    if ( BytesWritten != nullptr )
    {
        *BytesWritten = 0;
    }

    if ( Offset > static_cast< ULONG64 >( MAXLONGLONG ) )
    {
        return Io::StatusInvalidParameter;
    }

    Position.QuadPart = static_cast< LONGLONG >( Offset );

    return Transfer( TRUE, &Position, const_cast< PVOID >( Buffer ), Size, BytesWritten );
}

NTSTATUS
Io::File::GetSize(
    _Out_ ULONG64* Size
    ) const noexcept
{
    Io::Native::FileStandardInformation Standard = {};
    IO_STATUS_BLOCK                     IoStatus = {};

    *Size = 0;

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    const NTSTATUS Status = Io::Native::QueryInformationFile(
        Handle,
        IoStatus,
        &Standard,
        sizeof( Standard ),
        Io::Native::FileStandardInformationClass
    );

    if ( Io::Succeeded( Status ) )
    {
        *Size = static_cast< ULONG64 >( Standard.EndOfFile.QuadPart );
    }

    return Status;
}

NTSTATUS
Io::File::SetSize(
    _In_ ULONG64 Size
    ) noexcept
{
    Io::Native::FileEndOfFileInformation EndOfFile = {};
    IO_STATUS_BLOCK                      IoStatus  = {};

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    if ( Size > static_cast< ULONG64 >( MAXLONGLONG ) )
    {
        return Io::StatusInvalidParameter;
    }

    EndOfFile.EndOfFile.QuadPart = static_cast< LONGLONG >( Size );

    return Io::Native::SetInformationFile(
        Handle,
        IoStatus,
        &EndOfFile,
        sizeof( EndOfFile ),
        Io::Native::FileEndOfFileInformationClass
    );
}

NTSTATUS
Io::File::GetPosition(
    _Out_ ULONG64* Position
    ) const noexcept
{
    Io::Native::FilePositionInformation Current  = {};
    IO_STATUS_BLOCK                     IoStatus = {};

    *Position = 0;

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    const NTSTATUS Status = Io::Native::QueryInformationFile(
        Handle,
        IoStatus,
        &Current,
        sizeof( Current ),
        Io::Native::FilePositionInformationClass
    );

    if ( Io::Succeeded( Status ) )
    {
        *Position = static_cast< ULONG64 >( Current.CurrentByteOffset.QuadPart );
    }

    return Status;
}

NTSTATUS
Io::File::SetPosition(
    _In_ ULONG64 Position
    ) noexcept
{
    Io::Native::FilePositionInformation Current  = {};
    IO_STATUS_BLOCK                     IoStatus = {};

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    if ( Position > static_cast< ULONG64 >( MAXLONGLONG ) )
    {
        return Io::StatusInvalidParameter;
    }

    Current.CurrentByteOffset.QuadPart = static_cast< LONGLONG >( Position );

    return Io::Native::SetInformationFile(
        Handle,
        IoStatus,
        &Current,
        sizeof( Current ),
        Io::Native::FilePositionInformationClass
    );
}

NTSTATUS
Io::File::GetInformation(
    _Out_ FileInformation* Information
    ) const noexcept
{
    if ( Handle == nullptr )
    {
        *Information = {};

        return Io::StatusInvalidHandle;
    }

    return QueryHandleInformation( Handle, Information );
}

NTSTATUS
Io::File::Flush(
    VOID
    ) noexcept
{
    IO_STATUS_BLOCK IoStatus = {};

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    return Io::Native::FlushBuffersFile( Handle, IoStatus );
}

NTSTATUS
Io::QueryFileInformation(
    _In_z_ PCWSTR Path,
    _Out_ FileInformation* Information
    ) noexcept
{
    HANDLE Handle = nullptr;

    *Information = {};

    NTSTATUS Status =
        OpenHandle( Path, FILE_READ_ATTRIBUTES, ShareAll, Io::Native::DispositionOpen, 0, &Handle, nullptr );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Status = QueryHandleInformation( Handle, Information );

    Io::Native::Close( Handle );

    return Status;
}

BOOLEAN
Io::PathExists(
    _In_z_ PCWSTR Path
    ) noexcept
{
    FileInformation Information;

    return Io::Succeeded( Io::QueryFileInformation( Path, &Information ) );
}

NTSTATUS
Io::RemoveFile(
    _In_z_ PCWSTR Path
    ) noexcept
{
    HANDLE Handle = nullptr;

    NTSTATUS Status = OpenHandle(
        Path,
        DELETE,
        ShareAll,
        Io::Native::DispositionOpen,
        Io::Native::OptionNonDirectoryFile,
        &Handle,
        nullptr
    );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Status = MarkForDeletion( Handle );

    Io::Native::Close( Handle );

    return Status;
}

NTSTATUS
Io::MakeDirectory(
    _In_z_ PCWSTR Path,
    _Out_opt_ PBOOLEAN Created
    ) noexcept
{
    HANDLE    Handle = nullptr;
    ULONG_PTR Result = 0;

    if ( Created != nullptr )
    {
        *Created = FALSE;
    }

    const NTSTATUS Status = OpenHandle(
        Path,
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        Io::Native::DispositionOpenIf,
        Io::Native::OptionDirectoryFile,
        &Handle,
        &Result
    );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    if ( Created != nullptr )
    {
        *Created = Result == Io::Native::ResultCreated ? TRUE : FALSE;
    }

    Io::Native::Close( Handle );

    return Status;
}

NTSTATUS
Io::RemoveEmptyDirectory(
    _In_z_ PCWSTR Path
    ) noexcept
{
    HANDLE Handle = nullptr;

    NTSTATUS Status = OpenHandle(
        Path,
        DELETE,
        ShareAll,
        Io::Native::DispositionOpen,
        Io::Native::OptionDirectoryFile,
        &Handle,
        nullptr
    );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Status = MarkForDeletion( Handle );

    Io::Native::Close( Handle );

    return Status;
}

NTSTATUS
Io::EnumerateDirectory(
    _In_z_ PCWSTR Path,
    _In_ DirectoryCallback Callback,
    _In_opt_ PVOID Context
    ) noexcept
{
    Std::Vector< UCHAR > Buffer;
    Std::WideString      Name;
    HANDLE               Handle = nullptr;

    if ( !Buffer.Resize( DirectoryBufferSize ) )
    {
        return Io::StatusNoMemory;
    }

    NTSTATUS Status = OpenHandle(
        Path,
        FILE_LIST_DIRECTORY,
        ShareAll,
        Io::Native::DispositionOpen,
        Io::Native::OptionDirectoryFile,
        &Handle,
        nullptr
    );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    BOOLEAN Restart  = TRUE;
    BOOLEAN Continue = TRUE;

    while ( Continue != FALSE )
    {
        IO_STATUS_BLOCK IoStatus = {};

        Status = Io::Native::QueryDirectoryFile(
            Handle,
            IoStatus,
            Buffer.Data(),
            DirectoryBufferSize,
            Io::Native::FileDirectoryInformationClass,
            Restart
        );

        Restart = FALSE;

        if ( Status == Io::StatusNoMoreFiles || Status == Io::StatusNoSuchFile )
        {
            Status = Io::StatusSuccess;
            break;
        }

        if ( !Io::Succeeded( Status ) || IoStatus.Information == 0 )
        {
            break;
        }

        const UCHAR* Cursor = Buffer.Data();

        for ( ;; )
        {
            const Io::Native::FileDirectoryInformation* Information =
                reinterpret_cast< const Io::Native::FileDirectoryInformation* >( Cursor );
            const ULONG NameLength = Information->FileNameLength / sizeof( WCHAR );

            if ( IsDotEntry( Information->FileName, NameLength ) == FALSE )
            {
                if ( !Name.Assign( Std::WideStringView( Information->FileName, NameLength ) ) )
                {
                    Status = Io::StatusNoMemory;
                    break;
                }

                DirectoryEntry Entry;

                Entry.Name          = Name.NullTerminated();
                Entry.NameLength    = NameLength;
                Entry.Size          = static_cast< ULONG64 >( Information->EndOfFile.QuadPart );
                Entry.LastWriteTime = Information->LastWriteTime.QuadPart;
                Entry.Attributes    = Information->FileAttributes;
                Entry.Directory     = ( Information->FileAttributes & FILE_ATTRIBUTE_DIRECTORY ) != 0 ? TRUE : FALSE;

                if ( Callback( Entry, Context ) == FALSE )
                {
                    Continue = FALSE;
                    break;
                }
            }

            const ULONG_PTR Remaining = IoStatus.Information - static_cast< ULONG_PTR >( Cursor - Buffer.Data() );

            if ( Information->NextEntryOffset == 0 || Information->NextEntryOffset >= Remaining )
            {
                break;
            }

            Cursor += Information->NextEntryOffset;
        }

        if ( !Io::Succeeded( Status ) )
        {
            break;
        }
    }

    Io::Native::Close( Handle );

    return Status;
}

NTSTATUS
Io::ReadWholeFile(
    _In_z_ PCWSTR Path,
    _Out_ Std::Vector< UCHAR >& Contents
    ) noexcept
{
    File    Source;
    ULONG64 Size = 0;

    Contents.Clear();

    NTSTATUS Status = Source.Open( Path, FileAccess::Read, FileMode::OpenExisting );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Status = Source.GetSize( &Size );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    if ( Size > MAXLONG )
    {
        return Io::StatusIntegerOverflow;
    }

    if ( !Contents.Resize( static_cast< SIZE_T >( Size ) ) )
    {
        return Io::StatusNoMemory;
    }

    ULONG Total = 0;

    while ( Total < Size )
    {
        ULONG BytesRead = 0;

        Status = Source.Read( Contents.Data() + Total, static_cast< ULONG >( Size ) - Total, &BytesRead );

        if ( !Io::Succeeded( Status ) )
        {
            Contents.Clear();

            return Status;
        }

        if ( BytesRead == 0 )
        {
            break;
        }

        Total += BytesRead;
    }

    if ( !Contents.Resize( Total ) )
    {
        return Io::StatusNoMemory;
    }

    return Io::StatusSuccess;
}

NTSTATUS
Io::WriteWholeFile(
    _In_z_ PCWSTR Path,
    _In_reads_bytes_( Size ) const VOID* Contents,
    _In_ ULONG Size
    ) noexcept
{
    File  Target;
    ULONG BytesWritten = 0;

    NTSTATUS Status = Target.Open( Path, FileAccess::Write, FileMode::CreateAlways );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Status = Target.Write( Contents, Size, &BytesWritten );

    if ( Io::Succeeded( Status ) && BytesWritten != Size )
    {
        Status = Io::StatusEndOfFile;
    }

    return Status;
}

#if !defined( CRT_KERNEL_MODE )

NTSTATUS
Io::ToNtPath(
    _In_z_ PCWSTR Win32Path,
    _Out_ Std::WideString& NtPath
    ) noexcept
{
    Std::WideString FullPath;

    NtPath.Clear();

    const DWORD Required = GetFullPathNameW( Win32Path, 0, nullptr, nullptr );

    if ( Required == 0 )
    {
        return Io::StatusObjectNameInvalid;
    }

    if ( !FullPath.Resize( Required ) )
    {
        return Io::StatusNoMemory;
    }

    const DWORD Length = GetFullPathNameW( Win32Path, Required, FullPath.Data(), nullptr );

    if ( Length == 0 || Length >= Required || !FullPath.Resize( Length ) )
    {
        return Io::StatusObjectNameInvalid;
    }

    bool Appended = false;

    if ( FullPath.StartsWith( L"\\\\?\\" ) || FullPath.StartsWith( L"\\\\.\\" ) )
    {
        Appended = NtPath.Append( L"\\??\\" ) && NtPath.Append( FullPath.NullTerminated() + 4 );
    }
    else if ( FullPath.StartsWith( L"\\\\" ) )
    {
        Appended = NtPath.Append( L"\\??\\UNC\\" ) && NtPath.Append( FullPath.NullTerminated() + 2 );
    }
    else
    {
        Appended = NtPath.Append( L"\\??\\" ) && NtPath.Append( FullPath.NullTerminated() );
    }

    return Appended ? Io::StatusSuccess : Io::StatusNoMemory;
}

#endif
