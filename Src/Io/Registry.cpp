#include "Io/Registry.h"
#include "Crt/Memory/Memory.h"
#include "Crt/Text/String.h"
#include "Std/Core/Limits.h"
#include "Std/Core/Utility.h"

static constexpr ULONG InitialQuerySize = 256;
static constexpr ULONG MaximumRetries   = 8;
static constexpr ULONG UlongMaximum     = Std::NumericLimits< ULONG >::Maximum();

[[nodiscard]]
static BOOLEAN
NeedsLargerBuffer(
    _In_ NTSTATUS Status
    ) noexcept
{
    return Status == Io::StatusBufferOverflow || Status == Io::StatusBufferTooSmall ? TRUE : FALSE;
}

[[nodiscard]]
static ULONG
NextBufferSize(
    _In_ ULONG Current,
    _In_ ULONG Required
    ) noexcept
{
    if ( Required > Current )
    {
        return Required;
    }

    return Current <= UlongMaximum / 2 ? Current * 2 : UlongMaximum;
}

template< typename EnumerateType >
[[nodiscard]]
static NTSTATUS
EnumerateEntry(
    _In_ EnumerateType Enumerate,
    _In_ HANDLE Handle,
    _In_ ULONG Index,
    _In_ ULONG InformationClass,
    _Inout_ Std::Vector< UCHAR >& Buffer
    ) noexcept
{
    NTSTATUS Status = Io::StatusBufferTooSmall;

    for ( ULONG Attempt = 0; Attempt < MaximumRetries; Attempt++ )
    {
        ULONG ResultLength = 0;

        Status = Enumerate(
            Handle,
            Index,
            InformationClass,
            Buffer.Data(),
            static_cast< ULONG >( Buffer.Size() ),
            &ResultLength
        );

        if ( NeedsLargerBuffer( Status ) == FALSE )
        {
            return Status;
        }

        if ( !Buffer.Resize( NextBufferSize( static_cast< ULONG >( Buffer.Size() ), ResultLength ) ) )
        {
            return Io::StatusNoMemory;
        }
    }

    return Status;
}

Io::RegistryKey::RegistryKey(
    _Inout_ RegistryKey&& Other
    ) noexcept :
    Handle( Std::Exchange( Other.Handle, nullptr ) )
{
}

Io::RegistryKey&
Io::RegistryKey::operator=(
    _Inout_ RegistryKey&& Other
    ) noexcept
{
    if ( this != &Other )
    {
        Close();
        Handle = Std::Exchange( Other.Handle, nullptr );
    }

    return *this;
}

Io::RegistryKey::~RegistryKey(
    VOID
    )
{
    Close();
}

NTSTATUS
Io::RegistryKey::OpenOrCreate(
    _In_opt_ HANDLE Root,
    _In_z_ PCWSTR Path,
    _In_ ACCESS_MASK Access,
    _In_ BOOLEAN Create,
    _In_ ULONG Options,
    _Out_opt_ PBOOLEAN Created
    ) noexcept
{
    UNICODE_STRING    Name;
    OBJECT_ATTRIBUTES Attributes;
    HANDLE            NewHandle   = nullptr;
    ULONG             Disposition = 0;

    if ( Created != nullptr )
    {
        *Created = FALSE;
    }

    NTSTATUS Status = Io::Native::InitializeName( Name, Path );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Io::Native::InitializeAttributes( Attributes, Name, Root );

    if ( Create != FALSE )
    {
        Status = Io::Native::CreateKey( &NewHandle, Access, Attributes, Options, &Disposition );
    }
    else
    {
        Status = Io::Native::OpenKey( &NewHandle, Access, Attributes );
    }

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    Close();
    Handle = NewHandle;

    if ( Created != nullptr )
    {
        *Created = Disposition == Io::Native::KeyCreatedNew ? TRUE : FALSE;
    }

    return Status;
}

NTSTATUS
Io::RegistryKey::Open(
    _In_z_ PCWSTR Path,
    _In_ ACCESS_MASK Access
    ) noexcept
{
    return OpenOrCreate( nullptr, Path, Access, FALSE, 0, nullptr );
}

NTSTATUS
Io::RegistryKey::Open(
    _In_ const RegistryKey& Parent,
    _In_z_ PCWSTR Name,
    _In_ ACCESS_MASK Access
    ) noexcept
{
    if ( Parent.Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    return OpenOrCreate( Parent.Handle, Name, Access, FALSE, 0, nullptr );
}

NTSTATUS
Io::RegistryKey::Create(
    _In_z_ PCWSTR Path,
    _In_ ACCESS_MASK Access,
    _In_ ULONG Options,
    _Out_opt_ PBOOLEAN Created
    ) noexcept
{
    return OpenOrCreate( nullptr, Path, Access, TRUE, Options, Created );
}

NTSTATUS
Io::RegistryKey::Create(
    _In_ const RegistryKey& Parent,
    _In_z_ PCWSTR Name,
    _In_ ACCESS_MASK Access,
    _In_ ULONG Options,
    _Out_opt_ PBOOLEAN Created
    ) noexcept
{
    if ( Created != nullptr )
    {
        *Created = FALSE;
    }

    if ( Parent.Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    return OpenOrCreate( Parent.Handle, Name, Access, TRUE, Options, Created );
}

NTSTATUS
Io::RegistryKey::OpenCurrentUser(
    _In_ ACCESS_MASK Access
    ) noexcept
{
    UNICODE_STRING  Formatted;
    Std::WideString Path;

    NTSTATUS Status = Io::Native::FormatCurrentUserKeyPath( Formatted );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    const bool Copied = Path.Assign( Std::WideStringView( Formatted.Buffer, Formatted.Length / sizeof( WCHAR ) ) );

    Io::Native::FreeUnicodeString( Formatted );

    if ( !Copied )
    {
        return Io::StatusNoMemory;
    }

    return Open( Path.NullTerminated(), Access );
}

VOID
Io::RegistryKey::Close(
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
Io::RegistryKey::IsOpen(
    VOID
    ) const noexcept
{
    return Handle != nullptr ? TRUE : FALSE;
}

HANDLE
Io::RegistryKey::NativeHandle(
    VOID
    ) const noexcept
{
    return Handle;
}

NTSTATUS
Io::RegistryKey::SetValue(
    _In_opt_z_ PCWSTR Name,
    _In_ ULONG Type,
    _In_reads_bytes_opt_( Size ) const VOID* Data,
    _In_ ULONG Size
    ) noexcept
{
    UNICODE_STRING ValueName;

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    const NTSTATUS Status = Io::Native::InitializeName( ValueName, Name );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    return Io::Native::SetValueKey( Handle, ValueName, Type, Data, Size );
}

NTSTATUS
Io::RegistryKey::SetDword(
    _In_opt_z_ PCWSTR Name,
    _In_ ULONG Value
    ) noexcept
{
    return SetValue( Name, REG_DWORD, &Value, sizeof( Value ) );
}

NTSTATUS
Io::RegistryKey::SetQword(
    _In_opt_z_ PCWSTR Name,
    _In_ ULONG64 Value
    ) noexcept
{
    return SetValue( Name, REG_QWORD, &Value, sizeof( Value ) );
}

NTSTATUS
Io::RegistryKey::SetString(
    _In_opt_z_ PCWSTR Name,
    _In_z_ PCWSTR Value
    ) noexcept
{
    const SIZE_T Length = wcslen( Value ) + 1;

    if ( Length > UlongMaximum / sizeof( WCHAR ) )
    {
        return Io::StatusIntegerOverflow;
    }

    return SetValue( Name, REG_SZ, Value, static_cast< ULONG >( Length * sizeof( WCHAR ) ) );
}

NTSTATUS
Io::RegistryKey::QueryValue(
    _In_opt_z_ PCWSTR Name,
    _Out_opt_ PULONG Type,
    _Out_ Std::Vector< UCHAR >& Data
    ) const noexcept
{
    UNICODE_STRING       ValueName;
    Std::Vector< UCHAR > Buffer;
    ULONG                Size = InitialQuerySize;

    Data.Clear();

    if ( Type != nullptr )
    {
        *Type = REG_NONE;
    }

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    NTSTATUS Status = Io::Native::InitializeName( ValueName, Name );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    for ( ULONG Attempt = 0; Attempt < MaximumRetries; Attempt++ )
    {
        ULONG ResultLength = 0;

        if ( !Buffer.Resize( Size ) )
        {
            return Io::StatusNoMemory;
        }

        Status = Io::Native::QueryValueKey(
            Handle,
            ValueName,
            Io::Native::KeyValuePartialInformationClass,
            Buffer.Data(),
            Size,
            &ResultLength
        );

        if ( NeedsLargerBuffer( Status ) == FALSE )
        {
            break;
        }

        Size = NextBufferSize( Size, ResultLength );
    }

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    const Io::Native::KeyValuePartialInformation* Information =
        reinterpret_cast< const Io::Native::KeyValuePartialInformation* >( Buffer.Data() );
    const SIZE_T DataOffset = static_cast< SIZE_T >( FIELD_OFFSET( Io::Native::KeyValuePartialInformation, Data ) );

    if ( Information->DataLength > Buffer.Size() - DataOffset )
    {
        return Io::StatusBufferOverflow;
    }

    if ( !Data.Resize( Information->DataLength ) )
    {
        return Io::StatusNoMemory;
    }

    if ( Information->DataLength != 0 )
    {
        memcpy( Data.Data(), Information->Data, Information->DataLength );
    }

    if ( Type != nullptr )
    {
        *Type = Information->Type;
    }

    return Io::StatusSuccess;
}

NTSTATUS
Io::RegistryKey::QueryDword(
    _In_opt_z_ PCWSTR Name,
    _Out_ PULONG Value
    ) const noexcept
{
    Std::Vector< UCHAR > Data;
    ULONG                Type = REG_NONE;

    *Value = 0;

    const NTSTATUS Status = QueryValue( Name, &Type, Data );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    if ( Type != REG_DWORD || Data.Size() != sizeof( ULONG ) )
    {
        return Io::StatusObjectTypeMismatch;
    }

    memcpy( Value, Data.Data(), sizeof( ULONG ) );

    return Io::StatusSuccess;
}

NTSTATUS
Io::RegistryKey::QueryQword(
    _In_opt_z_ PCWSTR Name,
    _Out_ ULONG64* Value
    ) const noexcept
{
    Std::Vector< UCHAR > Data;
    ULONG                Type = REG_NONE;

    *Value = 0;

    const NTSTATUS Status = QueryValue( Name, &Type, Data );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    if ( Type != REG_QWORD || Data.Size() != sizeof( ULONG64 ) )
    {
        return Io::StatusObjectTypeMismatch;
    }

    memcpy( Value, Data.Data(), sizeof( ULONG64 ) );

    return Io::StatusSuccess;
}

NTSTATUS
Io::RegistryKey::QueryString(
    _In_opt_z_ PCWSTR Name,
    _Out_ Std::WideString& Value
    ) const noexcept
{
    Std::Vector< UCHAR > Data;
    ULONG                Type = REG_NONE;

    Value.Clear();

    const NTSTATUS Status = QueryValue( Name, &Type, Data );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    if ( Type != REG_SZ && Type != REG_EXPAND_SZ )
    {
        return Io::StatusObjectTypeMismatch;
    }

    const WCHAR* Characters = reinterpret_cast< const WCHAR* >( Data.Data() );
    SIZE_T       Length     = Data.Size() / sizeof( WCHAR );

    while ( Length > 0 && Characters[ Length - 1 ] == L'\0' )
    {
        Length--;
    }

    return Value.Assign( Std::WideStringView( Characters, Length ) ) ? Io::StatusSuccess : Io::StatusNoMemory;
}

NTSTATUS
Io::RegistryKey::DeleteValue(
    _In_opt_z_ PCWSTR Name
    ) noexcept
{
    UNICODE_STRING ValueName;

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    const NTSTATUS Status = Io::Native::InitializeName( ValueName, Name );

    if ( !Io::Succeeded( Status ) )
    {
        return Status;
    }

    return Io::Native::DeleteValueKey( Handle, ValueName );
}

NTSTATUS
Io::RegistryKey::DeleteKey(
    VOID
    ) noexcept
{
    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    const NTSTATUS Status = Io::Native::DeleteKey( Handle );

    if ( Io::Succeeded( Status ) )
    {
        Close();
    }

    return Status;
}

NTSTATUS
Io::RegistryKey::EnumerateSubkeys(
    _In_ RegistryKeyCallback Callback,
    _In_opt_ PVOID Context
    ) const noexcept
{
    Std::Vector< UCHAR > Buffer;
    Std::WideString      Name;

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    if ( !Buffer.Resize( InitialQuerySize * 2 ) )
    {
        return Io::StatusNoMemory;
    }

    for ( ULONG Index = 0;; Index++ )
    {
        const NTSTATUS Status =
            EnumerateEntry( Io::Native::EnumerateKey, Handle, Index, Io::Native::KeyBasicInformationClass, Buffer );

        if ( Status == Io::StatusNoMoreEntries )
        {
            return Io::StatusSuccess;
        }

        if ( !Io::Succeeded( Status ) )
        {
            return Status;
        }

        const Io::Native::KeyBasicInformation* Information =
            reinterpret_cast< const Io::Native::KeyBasicInformation* >( Buffer.Data() );

        if ( !Name.Assign( Std::WideStringView( Information->Name, Information->NameLength / sizeof( WCHAR ) ) ) )
        {
            return Io::StatusNoMemory;
        }

        if ( Callback( Name.NullTerminated(), Context ) == FALSE )
        {
            return Io::StatusSuccess;
        }
    }
}

NTSTATUS
Io::RegistryKey::EnumerateValues(
    _In_ RegistryValueCallback Callback,
    _In_opt_ PVOID Context
    ) const noexcept
{
    Std::Vector< UCHAR > Buffer;
    Std::WideString      Name;

    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    if ( !Buffer.Resize( InitialQuerySize * 2 ) )
    {
        return Io::StatusNoMemory;
    }

    for ( ULONG Index = 0;; Index++ )
    {
        const NTSTATUS Status = EnumerateEntry(
            Io::Native::EnumerateValueKey,
            Handle,
            Index,
            Io::Native::KeyValueBasicInformationClass,
            Buffer
        );

        if ( Status == Io::StatusNoMoreEntries )
        {
            return Io::StatusSuccess;
        }

        if ( !Io::Succeeded( Status ) )
        {
            return Status;
        }

        const Io::Native::KeyValueBasicInformation* Information =
            reinterpret_cast< const Io::Native::KeyValueBasicInformation* >( Buffer.Data() );

        if ( !Name.Assign( Std::WideStringView( Information->Name, Information->NameLength / sizeof( WCHAR ) ) ) )
        {
            return Io::StatusNoMemory;
        }

        if ( Callback( Name.NullTerminated(), Information->Type, Context ) == FALSE )
        {
            return Io::StatusSuccess;
        }
    }
}

NTSTATUS
Io::RegistryKey::Flush(
    VOID
    ) noexcept
{
    if ( Handle == nullptr )
    {
        return Io::StatusInvalidHandle;
    }

    return Io::Native::FlushKey( Handle );
}
