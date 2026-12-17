#pragma once

#include "Crt/Memory/Simd.h"
#include "Crt/Security/Hardening.h"
#include "Crt/Text/String.h"
#include "Std/Core/TypeTraits.h"

namespace Std::Internal
{
    template< typename CharacterType >
    [[nodiscard]]
    constexpr SIZE_T
    StringLength(
        _In_z_ const CharacterType* String
        )
    {
        if ( !IsConstantEvaluated() )
        {
            if constexpr ( IsSame< CharacterType, CHAR > )
            {
                return strlen( String );
            }
            else if constexpr ( IsSame< CharacterType, WCHAR > )
            {
                return wcslen( String );
            }
        }

        SIZE_T Length = 0;

        while ( String[ Length ] != CharacterType() )
        {
            Length++;
        }

        return Length;
    }

    template< typename CharacterType >
    [[nodiscard]]
    constexpr SIZE_T
    FindCharacter(
        _In_reads_( Count ) const CharacterType* Characters,
        _In_ CharacterType Character,
        _In_ SIZE_T Count
        )
    {
        for ( SIZE_T Index = 0; Index < Count; Index++ )
        {
            if ( Characters[ Index ] == Character )
            {
                return Index;
            }
        }

        return Count;
    }

    template< typename CharacterType >
    [[nodiscard]]
    constexpr INT
    CompareCharacters(
        _In_reads_( Count ) const CharacterType* Left,
        _In_reads_( Count ) const CharacterType* Right,
        _In_ SIZE_T Count
        )
    {
        using UnsignedCharacter = MakeUnsigned< CharacterType >;

        if ( !IsConstantEvaluated() )
        {
            if constexpr ( IsSame< CharacterType, CHAR > )
            {
                return CrtCompareBytes( Left, Right, Count );
            }
            else if constexpr ( IsSame< CharacterType, WCHAR > )
            {
                return CrtCompareWideCharacters( Left, Right, Count );
            }
        }

        for ( SIZE_T Index = 0; Index < Count; Index++ )
        {
            const UnsignedCharacter LeftCharacter  = static_cast< UnsignedCharacter >( Left[ Index ] );
            const UnsignedCharacter RightCharacter = static_cast< UnsignedCharacter >( Right[ Index ] );

            if ( LeftCharacter != RightCharacter )
            {
                return LeftCharacter < RightCharacter ? -1 : 1;
            }
        }

        return 0;
    }
}

namespace Std
{
    template< typename CharacterType >
    class BasicStringView
    {
    public:
        static constexpr SIZE_T NotFound = static_cast< SIZE_T >( -1 );

        constexpr BasicStringView(
            VOID
            ) noexcept :
            Characters( nullptr ),
            CharacterCount( 0 )
        {
        }

        constexpr BasicStringView(
            _In_z_ const CharacterType* String
            ) noexcept :
            Characters( String ),
            CharacterCount( String != nullptr ? Internal::StringLength( String ) : 0 )
        {
        }

        constexpr BasicStringView(
            _In_reads_opt_( Length ) const CharacterType* String,
            _In_ SIZE_T Length
            ) noexcept :
            Characters( String ),
            CharacterCount( Length )
        {
        }

        BasicStringView(
            _In_ decltype( nullptr )
            ) = delete;

        [[nodiscard]]
        constexpr const CharacterType*
        Data(
            VOID
            ) const noexcept
        {
            return Characters;
        }

        [[nodiscard]]
        constexpr SIZE_T
        Size(
            VOID
            ) const noexcept
        {
            return CharacterCount;
        }

        [[nodiscard]]
        constexpr bool
        IsEmpty(
            VOID
            ) const noexcept
        {
            return CharacterCount == 0;
        }

        [[nodiscard]]
        constexpr const CharacterType&
        operator[](
            _In_ SIZE_T Index
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( Index < CharacterCount ) )
            {
                return Crt::RangeSubstitute< const CharacterType >();
            }

            return Characters[ Index ];
        }

        [[nodiscard]]
        constexpr const CharacterType&
        Front(
            VOID
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( CharacterCount != 0 ) )
            {
                return Crt::RangeSubstitute< const CharacterType >();
            }

            return Characters[ 0 ];
        }

        [[nodiscard]]
        constexpr const CharacterType&
        Back(
            VOID
            ) const noexcept
        {
            if ( !CRT_CHECK_RANGE( CharacterCount != 0 ) )
            {
                return Crt::RangeSubstitute< const CharacterType >();
            }

            return Characters[ CharacterCount - 1 ];
        }

        [[nodiscard]]
        constexpr const CharacterType*
        begin(
            VOID
            ) const noexcept
        {
            return Characters;
        }

        [[nodiscard]]
        constexpr const CharacterType*
        end(
            VOID
            ) const noexcept
        {
            return Characters + CharacterCount;
        }

        constexpr VOID
        RemovePrefix(
            _In_ SIZE_T Count
            ) noexcept
        {
            Count           = Count < CharacterCount ? Count : CharacterCount;
            Characters     += Count;
            CharacterCount -= Count;
        }

        constexpr VOID
        RemoveSuffix(
            _In_ SIZE_T Count
            ) noexcept
        {
            CharacterCount -= Count < CharacterCount ? Count : CharacterCount;
        }

        [[nodiscard]]
        constexpr BasicStringView
        Substring(
            _In_ SIZE_T Offset,
            _In_ SIZE_T Count = NotFound
            ) const noexcept
        {
            if ( Offset > CharacterCount )
            {
                Offset = CharacterCount;
            }

            const SIZE_T Available = CharacterCount - Offset;

            return BasicStringView( Characters + Offset, Count < Available ? Count : Available );
        }

        [[nodiscard]]
        constexpr INT
        Compare(
            _In_ BasicStringView Other
            ) const noexcept
        {
            const SIZE_T CommonLength = CharacterCount < Other.CharacterCount ? CharacterCount : Other.CharacterCount;
            const INT    Result       = Internal::CompareCharacters( Characters, Other.Characters, CommonLength );

            if ( Result != 0 )
            {
                return Result;
            }

            if ( CharacterCount == Other.CharacterCount )
            {
                return 0;
            }

            return CharacterCount < Other.CharacterCount ? -1 : 1;
        }

        [[nodiscard]]
        constexpr bool
        StartsWith(
            _In_ BasicStringView Prefix
            ) const noexcept
        {
            return CharacterCount >= Prefix.CharacterCount &&
                   Internal::CompareCharacters( Characters, Prefix.Characters, Prefix.CharacterCount ) == 0;
        }

        [[nodiscard]]
        constexpr bool
        EndsWith(
            _In_ BasicStringView Suffix
            ) const noexcept
        {
            return CharacterCount >= Suffix.CharacterCount &&
                   Internal::CompareCharacters(
                       Characters + ( CharacterCount - Suffix.CharacterCount ),
                       Suffix.Characters,
                       Suffix.CharacterCount
                   ) == 0;
        }

        [[nodiscard]]
        constexpr SIZE_T
        Find(
            _In_ CharacterType Character,
            _In_ SIZE_T Offset = 0
            ) const noexcept
        {
            if ( Offset >= CharacterCount )
            {
                return NotFound;
            }

            if ( !IsConstantEvaluated() )
            {
                const SIZE_T Remaining = CharacterCount - Offset;
                SIZE_T       Index     = Remaining;

                if constexpr ( IsSame< CharacterType, CHAR > )
                {
                    Index = CrtFindByte(
                        reinterpret_cast< const UCHAR* >( Characters + Offset ),
                        static_cast< UCHAR >( Character ),
                        Remaining
                    );
                }
                else if constexpr ( IsSame< CharacterType, WCHAR > )
                {
                    Index = CrtFindWide( Characters + Offset, Character, Remaining );
                }
                else
                {
                    Index = Internal::FindCharacter( Characters + Offset, Character, Remaining );
                }

                return Index < Remaining ? Offset + Index : NotFound;
            }

            const SIZE_T Index = Internal::FindCharacter( Characters + Offset, Character, CharacterCount - Offset );

            return Index < CharacterCount - Offset ? Offset + Index : NotFound;
        }

        [[nodiscard]]
        constexpr SIZE_T
        Find(
            _In_ BasicStringView Pattern,
            _In_ SIZE_T Offset = 0
            ) const noexcept
        {
            if ( Pattern.CharacterCount > CharacterCount || Offset > CharacterCount - Pattern.CharacterCount )
            {
                return NotFound;
            }

            if ( !IsConstantEvaluated() )
            {
                if constexpr ( IsSame< CharacterType, CHAR > || IsSame< CharacterType, WCHAR > )
                {
                    SIZE_T Index = Crt::SubstringNotFound;

                    if constexpr ( IsSame< CharacterType, CHAR > )
                    {
                        Index = Crt::FindNarrowSubstring(
                            Characters + Offset,
                            CharacterCount - Offset,
                            Pattern.Characters,
                            Pattern.CharacterCount
                        );
                    }
                    else
                    {
                        Index = Crt::FindWideSubstring(
                            Characters + Offset,
                            CharacterCount - Offset,
                            Pattern.Characters,
                            Pattern.CharacterCount
                        );
                    }

                    return Index != Crt::SubstringNotFound ? Offset + Index : NotFound;
                }
            }

            for ( SIZE_T Index = Offset; Index <= CharacterCount - Pattern.CharacterCount; Index++ )
            {
                if ( Internal::CompareCharacters( Characters + Index, Pattern.Characters, Pattern.CharacterCount ) ==
                     0 )
                {
                    return Index;
                }
            }

            return NotFound;
        }

        [[nodiscard]]
        constexpr SIZE_T
        ReverseFind(
            _In_ CharacterType Character,
            _In_ SIZE_T Offset = NotFound
            ) const noexcept
        {
            if ( CharacterCount == 0 )
            {
                return NotFound;
            }

            SIZE_T Index = Offset < CharacterCount - 1 ? Offset : CharacterCount - 1;

            if ( !IsConstantEvaluated() )
            {
                if constexpr ( IsSame< CharacterType, CHAR > )
                {
                    const SIZE_T Found = CrtFindLastByte(
                        reinterpret_cast< const UCHAR* >( Characters ),
                        static_cast< UCHAR >( Character ),
                        Index + 1
                    );

                    return Found <= Index ? Found : NotFound;
                }
                else if constexpr ( IsSame< CharacterType, WCHAR > )
                {
                    const SIZE_T Found = CrtFindLastWide( Characters, Character, Index + 1 );

                    return Found <= Index ? Found : NotFound;
                }
            }

            for ( ;; )
            {
                if ( Characters[ Index ] == Character )
                {
                    return Index;
                }

                if ( Index == 0 )
                {
                    return NotFound;
                }

                Index--;
            }
        }

        [[nodiscard]]
        constexpr SIZE_T
        ReverseFind(
            _In_ BasicStringView Pattern,
            _In_ SIZE_T Offset = NotFound
            ) const noexcept
        {
            if ( Pattern.CharacterCount > CharacterCount )
            {
                return NotFound;
            }

            const SIZE_T LastStart = CharacterCount - Pattern.CharacterCount;
            SIZE_T       Index     = Offset < LastStart ? Offset : LastStart;

            for ( ;; )
            {
                if ( Internal::CompareCharacters( Characters + Index, Pattern.Characters, Pattern.CharacterCount ) ==
                     0 )
                {
                    return Index;
                }

                if ( Index == 0 )
                {
                    return NotFound;
                }

                Index--;
            }
        }

        [[nodiscard]]
        constexpr bool
        Contains(
            _In_ BasicStringView Pattern
            ) const noexcept
        {
            return Find( Pattern ) != NotFound;
        }

        [[nodiscard]]
        constexpr bool
        Contains(
            _In_ CharacterType Character
            ) const noexcept
        {
            return Find( Character ) != NotFound;
        }

        [[nodiscard]]
        friend constexpr bool
        operator==(
            _In_ BasicStringView Left,
            _In_ BasicStringView Right
            ) noexcept
        {
            return Left.CharacterCount == Right.CharacterCount &&
                   Internal::CompareCharacters( Left.Characters, Right.Characters, Left.CharacterCount ) == 0;
        }

        [[nodiscard]]
        friend constexpr bool
        operator<(
            _In_ BasicStringView Left,
            _In_ BasicStringView Right
            ) noexcept
        {
            return Left.Compare( Right ) < 0;
        }

    private:
        const CharacterType* Characters;
        SIZE_T               CharacterCount;
    };

    using StringView     = BasicStringView< CHAR >;
    using WideStringView = BasicStringView< WCHAR >;
}
