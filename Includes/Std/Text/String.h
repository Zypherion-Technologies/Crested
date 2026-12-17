#pragma once

#include "Crt/Security/Hardening.h"
#include "Std/Core/Utility.h"
#include "Std/Memory/Allocator.h"
#include "Std/Text/StringView.h"

namespace Std
{
    template< typename CharacterType, typename AllocatorType = Allocator< CharacterType > >
    class BasicString
    {
    public:
        using ViewType = BasicStringView< CharacterType >;

        static constexpr SIZE_T NotFound = ViewType::NotFound;

        constexpr BasicString(
            VOID
            ) noexcept :
            Characters( nullptr ),
            CharacterCount( 0 ),
            CharacterCapacity( 0 )
        {
        }

        BasicString(
            _Inout_ BasicString&& Other
            ) noexcept :
            Characters( Exchange( Other.Characters, nullptr ) ),
            CharacterCount( Exchange( Other.CharacterCount, 0 ) ),
            CharacterCapacity( Exchange( Other.CharacterCapacity, 0 ) )
        {
        }

        BasicString(
            _In_ const BasicString& Other
            ) = delete;

        ~BasicString(
            VOID
            )
        {
            Release();
        }

        BasicString&
        operator=(
            _Inout_ BasicString&& Other
            ) noexcept
        {
            if ( this != &Other )
            {
                Release();

                Characters        = Exchange( Other.Characters, nullptr );
                CharacterCount    = Exchange( Other.CharacterCount, 0 );
                CharacterCapacity = Exchange( Other.CharacterCapacity, 0 );
            }

            return *this;
        }

        BasicString&
        operator=(
            _In_ const BasicString& Other
            ) = delete;

        [[nodiscard]]
        bool
        Assign(
            _In_ ViewType Text
            )
        {
            if ( Text.Size() > CharacterCapacity || IsAliasOf( Text ) )
            {
                BasicString Replacement;

                if ( !Replacement.Append( Text ) )
                {
                    return false;
                }

                *this = Std::Move( Replacement );
                return true;
            }

            if ( Characters == nullptr )
            {
                return true;
            }

            CopyCharacters( Characters, Text.Data(), Text.Size() );
            SetCount( Text.Size() );

            return true;
        }

        [[nodiscard]]
        bool
        CopyFrom(
            _In_ const BasicString& Other
            )
        {
            return Assign( Other.View() );
        }

        [[nodiscard]]
        bool
        Reserve(
            _In_ SIZE_T Capacity
            )
        {
            if ( Capacity <= CharacterCapacity )
            {
                return true;
            }

            if ( Capacity > MaximumSize )
            {
                return false;
            }

            CharacterType* Replacement = AllocatorType::Allocate( Capacity + 1 );

            if ( Replacement == nullptr )
            {
                return false;
            }

            CopyCharacters( Replacement, Characters, CharacterCount );
            Replacement[ CharacterCount ] = CharacterType();

            AllocatorType::Deallocate( Characters, CharacterCapacity + 1 );

            Characters        = Replacement;
            CharacterCapacity = Capacity;

            return true;
        }

        [[nodiscard]]
        bool
        Append(
            _In_ ViewType Text
            )
        {
            if ( Text.IsEmpty() )
            {
                return true;
            }

            if ( Text.Size() > MaximumSize - CharacterCount )
            {
                return false;
            }

            const SIZE_T NewCount = CharacterCount + Text.Size();

            if ( NewCount > CharacterCapacity )
            {
                const SIZE_T   NewCapacity = GrowthCapacity( NewCount );
                CharacterType* Replacement = AllocatorType::Allocate( NewCapacity + 1 );

                if ( Replacement == nullptr )
                {
                    return false;
                }

                CopyCharacters( Replacement, Characters, CharacterCount );
                CopyCharacters( Replacement + CharacterCount, Text.Data(), Text.Size() );

                AllocatorType::Deallocate( Characters, CharacterCapacity + 1 );

                Characters        = Replacement;
                CharacterCapacity = NewCapacity;
            }
            else
            {
                CopyCharacters( Characters + CharacterCount, Text.Data(), Text.Size() );
            }

            SetCount( NewCount );

            return true;
        }

        [[nodiscard]]
        bool
        Append(
            _In_ CharacterType Character
            )
        {
            return Append( ViewType( &Character, 1 ) );
        }

        [[nodiscard]]
        bool
        PushBack(
            _In_ CharacterType Character
            )
        {
            return Append( Character );
        }

        [[nodiscard]]
        bool
        Insert(
            _In_ SIZE_T Offset,
            _In_ ViewType Text
            )
        {
            if ( Text.IsEmpty() )
            {
                return true;
            }

            if ( Offset > CharacterCount )
            {
                Offset = CharacterCount;
            }

            if ( Text.Size() > MaximumSize - CharacterCount )
            {
                return false;
            }

            const SIZE_T NewCount = CharacterCount + Text.Size();

            if ( NewCount > CharacterCapacity || IsAliasOf( Text ) )
            {
                BasicString Replacement;

                if (
                    !Replacement.Reserve( GrowthCapacity( NewCount ) )   ||
                    !Replacement.Append( View().Substring( 0, Offset ) ) ||
                    !Replacement.Append( Text )                          ||
                    !Replacement.Append( View().Substring( Offset ) )
                   )
                {
                    return false;
                }

                *this = Std::Move( Replacement );
                return true;
            }

            MoveCharacters( Characters + Offset + Text.Size(), Characters + Offset, CharacterCount - Offset );
            CopyCharacters( Characters + Offset, Text.Data(), Text.Size() );
            SetCount( NewCount );

            return true;
        }

        [[nodiscard]]
        bool
        Resize(
            _In_ SIZE_T Count,
            _In_ CharacterType Fill = CharacterType()
            )
        {
            if ( Count > CharacterCount )
            {
                if ( !Reserve( Count ) )
                {
                    return false;
                }

                for ( SIZE_T Index = CharacterCount; Index < Count; Index++ )
                {
                    Characters[ Index ] = Fill;
                }
            }

            if ( Characters != nullptr )
            {
                SetCount( Count );
            }

            return true;
        }

        VOID
        Erase(
            _In_ SIZE_T Offset,
            _In_ SIZE_T Count = NotFound
            ) noexcept
        {
            if ( Offset >= CharacterCount )
            {
                return;
            }

            const SIZE_T Available = CharacterCount - Offset;
            const SIZE_T Removed   = Count < Available ? Count : Available;

            MoveCharacters( Characters + Offset, Characters + Offset + Removed, Available - Removed );
            SetCount( CharacterCount - Removed );
        }

        VOID
        PopBack(
            VOID
            ) noexcept
        {
            if ( CharacterCount != 0 )
            {
                SetCount( CharacterCount - 1 );
            }
        }

        VOID
        Clear(
            VOID
            ) noexcept
        {
            if ( Characters != nullptr )
            {
                SetCount( 0 );
            }
        }

        [[nodiscard]]
        const CharacterType*
        NullTerminated(
            VOID
            ) const noexcept
        {
            return Characters != nullptr ? Characters : EmptyString;
        }

        [[nodiscard]]
        CharacterType*
        Data(
            VOID
            ) noexcept
        {
            return Characters != nullptr ? Characters : const_cast< CharacterType* >( EmptyString );
        }

        [[nodiscard]]
        const CharacterType*
        Data(
            VOID
            ) const noexcept
        {
            return NullTerminated();
        }

        [[nodiscard]]
        SIZE_T
        Size(
            VOID
            ) const noexcept
        {
            return CharacterCount;
        }

        [[nodiscard]]
        SIZE_T
        Capacity(
            VOID
            ) const noexcept
        {
            return CharacterCapacity;
        }

        [[nodiscard]]
        bool
        IsEmpty(
            VOID
            ) const noexcept
        {
            return CharacterCount == 0;
        }

        [[nodiscard]]
        CharacterType&
        operator[](
            _In_ SIZE_T Index
            ) noexcept
        {
            if ( !CRT_CHECK_RANGE( Index < CharacterCount ) )
            {
                return Crt::RangeSubstitute< CharacterType >();
            }

            return Characters[ Index ];
        }

        [[nodiscard]]
        const CharacterType&
        operator[](
            _In_ SIZE_T Index
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( Index <= CharacterCount ) )
            {
                return Crt::RangeSubstitute< const CharacterType >();
            }

            return NullTerminated()[ Index ];
        }

        [[nodiscard]]
        ViewType
        View(
            VOID
            ) const noexcept
        {
            return ViewType( NullTerminated(), CharacterCount );
        }

        [[nodiscard]]
        operator ViewType(
            VOID
            ) const noexcept
        {
            return View();
        }

        [[nodiscard]]
        SIZE_T
        Find(
            _In_ ViewType Pattern,
            _In_ SIZE_T Offset = 0
            ) const noexcept
        {
            return View().Find( Pattern, Offset );
        }

        [[nodiscard]]
        SIZE_T
        Find(
            _In_ CharacterType Character,
            _In_ SIZE_T Offset = 0
            ) const noexcept
        {
            return View().Find( Character, Offset );
        }

        [[nodiscard]]
        bool
        StartsWith(
            _In_ ViewType Prefix
            ) const noexcept
        {
            return View().StartsWith( Prefix );
        }

        [[nodiscard]]
        bool
        EndsWith(
            _In_ ViewType Suffix
            ) const noexcept
        {
            return View().EndsWith( Suffix );
        }

        [[nodiscard]]
        CharacterType*
        begin(
            VOID
            ) noexcept
        {
            return Characters;
        }

        [[nodiscard]]
        const CharacterType*
        begin(
            VOID
            ) const noexcept
        {
            return NullTerminated();
        }

        [[nodiscard]]
        CharacterType*
        end(
            VOID
            ) noexcept
        {
            return Characters + CharacterCount;
        }

        [[nodiscard]]
        const CharacterType*
        end(
            VOID
            ) const noexcept
        {
            return NullTerminated() + CharacterCount;
        }

        [[nodiscard]]
        friend bool
        operator==(
            _In_ const BasicString& Left,
            _In_ ViewType Right
            ) noexcept
        {
            return Left.View() == Right;
        }

    private:
        static constexpr SIZE_T        MaximumSize      = AllocatorType::MaximumCount - 1;
        static constexpr SIZE_T        MinimumCapacity  = 15;
        static constexpr CharacterType EmptyString[ 1 ] = {};

        [[nodiscard]]
        SIZE_T
        GrowthCapacity(
            _In_ SIZE_T Required
            ) const noexcept
        {
            SIZE_T Capacity = CharacterCapacity < MaximumSize / 2 ? CharacterCapacity * 2 : MaximumSize;

            if ( Capacity < MinimumCapacity )
            {
                Capacity = MinimumCapacity;
            }

            return Capacity > Required ? Capacity : Required;
        }

        [[nodiscard]]
        bool
        IsAliasOf(
            _In_ ViewType Text
            ) const noexcept
        {
            const ULONG_PTR Address = reinterpret_cast< ULONG_PTR >( Text.Data() );
            const ULONG_PTR First   = reinterpret_cast< ULONG_PTR >( Characters );
            const ULONG_PTR Last    = reinterpret_cast< ULONG_PTR >( Characters + CharacterCapacity );

            return Characters != nullptr && Address >= First && Address <= Last;
        }

        VOID
        SetCount(
            _In_ SIZE_T Count
            ) noexcept
        {
            CharacterCount               = Count;
            Characters[ CharacterCount ] = CharacterType();
        }

        static VOID
        CopyCharacters(
            _Out_writes_( Count ) CharacterType* Destination,
            _In_reads_( Count ) const CharacterType* Source,
            _In_ SIZE_T Count
            ) noexcept
        {
            if ( Count != 0 )
            {
                memcpy( Destination, Source, Count * sizeof( CharacterType ) );
            }
        }

        static VOID
        MoveCharacters(
            _Out_writes_( Count ) CharacterType* Destination,
            _In_reads_( Count ) const CharacterType* Source,
            _In_ SIZE_T Count
            ) noexcept
        {
            if ( Count != 0 )
            {
                memmove( Destination, Source, Count * sizeof( CharacterType ) );
            }
        }

        VOID
        Release(
            VOID
            ) noexcept
        {
            if ( Characters != nullptr )
            {
                AllocatorType::Deallocate( Characters, CharacterCapacity + 1 );
            }

            Characters        = nullptr;
            CharacterCount    = 0;
            CharacterCapacity = 0;
        }

        CharacterType* Characters;
        SIZE_T         CharacterCount;
        SIZE_T         CharacterCapacity;
    };

    using String     = BasicString< CHAR >;
    using WideString = BasicString< WCHAR >;
}
