#pragma once

#include "Std/Containers/Vector.h"
#include "Std/Text/String.h"
#include "Std/Text/StringView.h"

namespace Std
{
    enum class RegexOptions : ULONG
    {
        None       = 0x0,
        IgnoreCase = 0x1,
        Multiline  = 0x2,
        DotAll     = 0x4
    };

    [[nodiscard]]
    constexpr RegexOptions
    operator|(
        _In_ RegexOptions Left,
        _In_ RegexOptions Right
        ) noexcept
    {
        return static_cast< RegexOptions >( static_cast< ULONG >( Left ) | static_cast< ULONG >( Right ) );
    }

    [[nodiscard]]
    constexpr bool
    HasRegexOption(
        _In_ RegexOptions Options,
        _In_ RegexOptions Option
        ) noexcept
    {
        return ( static_cast< ULONG >( Options ) & static_cast< ULONG >( Option ) ) != 0;
    }

    enum class RegexError : ULONG
    {
        None,
        NotCompiled,
        OutOfMemory,
        MissingParenthesis,
        UnmatchedParenthesis,
        MissingBracket,
        InvalidEscape,
        InvalidRange,
        NothingToRepeat,
        RepeatTooLarge,
        TooComplex,
        Unsupported
    };

    [[nodiscard]]
    PCSTR
    GetRegexErrorName(
        _In_ RegexError Error
        ) noexcept;
}

namespace Std::Internal
{
    inline constexpr ULONG  RegexNoValue             = 0xFFFFFFFFUL;
    inline constexpr ULONG  RegexMaximumCodePoint    = 0x10FFFF;
    inline constexpr ULONG  RegexMaximumRepeat       = 1000;
    inline constexpr ULONG  RegexMaximumGroups       = 1000;
    inline constexpr SIZE_T RegexMaximumNesting      = 1000;
    inline constexpr SIZE_T RegexMaximumInstructions = 30000;

#if defined( CRT_KERNEL_MODE )
    inline constexpr SIZE_T RegexMaximumThreadSlots = 0x10000;
    inline constexpr ULONG  RegexMaximumDfaStates   = 0x200;
#else
    inline constexpr SIZE_T RegexMaximumThreadSlots = 0x100000;
    inline constexpr ULONG  RegexMaximumDfaStates   = 0x2000;
#endif

    inline constexpr ULONG RegexDfaUnknown = 0xFFFFFFFFUL;
    inline constexpr ULONG RegexDfaDead    = 0xFFFFFFFEUL;
    inline constexpr UCHAR RegexDfaOpen    = 0x1;
    inline constexpr UCHAR RegexDfaMatch   = 0x2;
    inline constexpr UCHAR RegexDfaFresh   = 0x4;
    inline constexpr ULONG RegexDfaSpecial = 0x80000000UL;

    enum class RegexOpcode : UCHAR
    {
        Character,
        CharacterFolded,
        Any,
        AnyExceptNewline,
        Class,
        Split,
        Jump,
        Save,
        AssertTextBegin,
        AssertTextEnd,
        AssertLineBegin,
        AssertLineEnd,
        AssertWordBoundary,
        AssertNotWordBoundary,
        Match
    };

    enum class RegexMode : UCHAR
    {
        Search,
        FullMatch,
        SearchExists,
        FullMatchExists
    };

    struct RegexInstruction
    {
        RegexOpcode Opcode;
        ULONG       Argument;
        LONG        Next;
        LONG        Alternate;
    };

    struct RegexRange
    {
        ULONG First;
        ULONG Last;
    };

    struct RegexClass
    {
        ULONG RangeOffset;
        ULONG RangeCount;
        ULONG AsciiBits[ 4 ];
        bool  Negated;
    };

    struct RegexFrame
    {
        ULONG GroupStart;
        ULONG AlternativeStart;
        ULONG PendingJump;
        ULONG CaptureIndex;
    };

    struct RegexThreadList
    {
        ULONG   Count;
        PULONG  ProgramCounters;
        SIZE_T* Slots;
    };

    struct RegexProgram
    {
        Vector< RegexInstruction > Instructions;
        Vector< RegexClass >       Classes;
        Vector< RegexRange >       Ranges;
        ULONG                      CaptureCount = 0;
        ULONG                      ThreadLimit  = 0;
        Vector< ULONG >            Prefix;
        ULONG                      FirstUnit                   = RegexNoValue;
        bool                       AnchoredStart               = false;
        bool                       LiteralOnly                 = false;
        bool                       DfaEligible                 = false;
        ULONG                      Identity                    = 0;
        ULONG                      ByteClassCount              = 0;
        UCHAR                      ByteClasses[ 256 ]          = {};
        UCHAR                      ClassRepresentatives[ 256 ] = {};
    };

    struct RegexDfaState
    {
        ULONG ListOffset;
        ULONG ListCount;
        ULONG Hash;
        UCHAR Flags;
    };

    struct RegexDfaCache
    {
        Vector< RegexDfaState > States;
        Vector< ULONG >         Lists;
        Vector< ULONG >         Transitions;
        Vector< ULONG >         Table;
        Vector< ULONG >         Scratch;
        Vector< ULONG >         Visited;
        Vector< ULONG >         Stack;
        Vector< UCHAR >         StartSelf;
        ULONG                   StartSet     = 0;
        ULONG                   StartSetSize = 0;
        ULONG                   Identity     = 0;
        ULONG                   Generation   = 0;
        ULONG                   Start        = RegexDfaUnknown;
    };

    class RegexBuilder
    {
    public:
        RegexBuilder(
            _In_reads_( PatternLength ) const ULONG* PatternCodePoints,
            _In_ SIZE_T PatternLength,
            _In_ RegexOptions BuildOptions,
            _Inout_ RegexProgram& Output
            ) noexcept;

        [[nodiscard]]
        RegexError
        Build(
            VOID
            );

        [[nodiscard]]
        SIZE_T
        GetErrorPosition(
            VOID
            ) const noexcept
        {
            return ErrorPosition;
        }

    private:
        [[nodiscard]]
        bool
        HasOption(
            _In_ RegexOptions Option
            ) const noexcept
        {
            return HasRegexOption( Options, Option );
        }

        [[nodiscard]]
        ULONG
        NextInstruction(
            VOID
            ) const noexcept
        {
            return static_cast< ULONG >( Program.Instructions.Size() );
        }

        [[nodiscard]]
        RegexError
        Emit(
            _In_ RegexOpcode Opcode,
            _In_ ULONG Argument = 0,
            _In_ LONG Next = 0,
            _In_ LONG Alternate = 0
            );

        [[nodiscard]]
        RegexError
        EmitLiteral(
            _In_ ULONG CodePoint
            );

        [[nodiscard]]
        RegexError
        AppendInstructions(
            _In_reads_( Count ) const RegexInstruction* Instructions,
            _In_ SIZE_T Count
            );

        [[nodiscard]]
        RegexError
        OpenGroup(
            VOID
            );

        [[nodiscard]]
        RegexError
        CloseGroup(
            VOID
            );

        [[nodiscard]]
        RegexError
        AddAlternative(
            VOID
            );

        VOID
        PatchJumps(
            _In_ ULONG Head,
            _In_ ULONG Target
            ) noexcept;

        [[nodiscard]]
        RegexError
        ParseQuantifier(
            _In_ ULONG Minimum,
            _In_ ULONG Maximum
            );

        [[nodiscard]]
        RegexError
        ParseBraces(
            VOID
            );

        [[nodiscard]]
        RegexError
        Repeat(
            _In_ ULONG Minimum,
            _In_ ULONG Maximum,
            _In_ bool Lazy
            );

        [[nodiscard]]
        RegexError
        ParseEscape(
            VOID
            );

        [[nodiscard]]
        RegexError
        ParseLiteralEscape(
            _Out_ ULONG& Value
            );

        [[nodiscard]]
        RegexError
        ParseHexadecimal(
            _In_ SIZE_T MinimumDigits,
            _In_ SIZE_T MaximumDigits,
            _Out_ ULONG& Value
            );

        [[nodiscard]]
        RegexError
        ParseClass(
            VOID
            );

        [[nodiscard]]
        RegexError
        ParseClassAtom(
            _Out_ ULONG& Value,
            _Out_ ULONG& Shorthand
            );

        [[nodiscard]]
        RegexError
        AddRange(
            _In_ ULONG First,
            _In_ ULONG Last
            );

        [[nodiscard]]
        RegexError
        AddShorthand(
            _In_ ULONG Shorthand
            );

        [[nodiscard]]
        RegexError
        CommitClass(
            _In_ bool Negated
            );

        [[nodiscard]]
        RegexError
        Finish(
            VOID
            );

        VOID
        Analyze(
            VOID
            );

        const ULONG*         Pattern;
        SIZE_T               Length;
        SIZE_T               Index;
        SIZE_T               ErrorPosition;
        RegexOptions         Options;
        RegexProgram&        Program;
        Vector< RegexFrame > Frames;
        Vector< RegexRange > PendingRanges;
        ULONG                LastAtom;
    };
}

namespace Std
{
    template< typename CharacterType >
    class BasicRegex;

    class RegexMatch
    {
    public:
        static constexpr SIZE_T NotFound = static_cast< SIZE_T >( -1 );

        RegexMatch(
            VOID
            ) noexcept = default;

        RegexMatch(
            _Inout_ RegexMatch&& Other
            ) noexcept = default;

        RegexMatch&
        operator=(
            _Inout_ RegexMatch&& Other
            ) noexcept = default;

        RegexMatch(
            _In_ const RegexMatch& Other
            ) = delete;

        RegexMatch&
        operator=(
            _In_ const RegexMatch& Other
            ) = delete;

        [[nodiscard]]
        ULONG
        GroupCount(
            VOID
            ) const noexcept;

        [[nodiscard]]
        bool
        IsGroupMatched(
            _In_ ULONG Group
            ) const noexcept;

        [[nodiscard]]
        SIZE_T
        Position(
            _In_ ULONG Group = 0
            ) const noexcept;

        [[nodiscard]]
        SIZE_T
        Length(
            _In_ ULONG Group = 0
            ) const noexcept;

        [[nodiscard]]
        SIZE_T
        End(
            _In_ ULONG Group = 0
            ) const noexcept;

        [[nodiscard]]
        bool
        IsOutOfMemory(
            VOID
            ) const noexcept;

    private:
        template< typename CharacterType >
        friend class BasicRegex;

        [[nodiscard]]
        bool
        Prepare(
            _In_ SIZE_T InstructionCount,
            _In_ SIZE_T ThreadLimit,
            _In_ SIZE_T SlotCount
            );

        Vector< SIZE_T > Slots;
        Vector< SIZE_T > ThreadSlots;
        Vector< ULONG >  ThreadProgramCounters;
        Vector< SIZE_T > Visited;
        Vector< SIZE_T > Stack;
        Vector< SIZE_T > Working;
        ULONG            Groups      = 0;
        bool             OutOfMemory = false;

        Internal::RegexDfaCache Dfa;
    };

    template< typename CharacterType >
    class BasicRegex
    {
    public:
        using ViewType   = BasicStringView< CharacterType >;
        using StringType = BasicString< CharacterType >;

        BasicRegex(
            VOID
            ) noexcept = default;

        BasicRegex(
            _Inout_ BasicRegex&& Other
            ) noexcept = default;

        BasicRegex&
        operator=(
            _Inout_ BasicRegex&& Other
            ) noexcept = default;

        BasicRegex(
            _In_ const BasicRegex& Other
            ) = delete;

        BasicRegex&
        operator=(
            _In_ const BasicRegex& Other
            ) = delete;

        [[nodiscard]]
        RegexError
        Compile(
            _In_ ViewType Pattern,
            _In_ RegexOptions Options = RegexOptions::None
            );

        [[nodiscard]]
        bool
        IsCompiled(
            VOID
            ) const noexcept
        {
            return !Compiled.Instructions.IsEmpty();
        }

        [[nodiscard]]
        RegexError
        GetError(
            VOID
            ) const noexcept
        {
            return Error;
        }

        [[nodiscard]]
        SIZE_T
        GetErrorOffset(
            VOID
            ) const noexcept
        {
            return ErrorOffset;
        }

        [[nodiscard]]
        ULONG
        GetGroupCount(
            VOID
            ) const noexcept
        {
            return Compiled.CaptureCount != 0 ? Compiled.CaptureCount - 1 : 0;
        }

        [[nodiscard]]
        bool
        IsMatch(
            _In_ ViewType Text
            ) const;

        [[nodiscard]]
        bool
        IsFullMatch(
            _In_ ViewType Text
            ) const;

        [[nodiscard]]
        bool
        Search(
            _In_ ViewType Text,
            _Inout_ RegexMatch& Match,
            _In_ SIZE_T Offset = 0
            ) const;

        [[nodiscard]]
        bool
        FullMatch(
            _In_ ViewType Text,
            _Inout_ RegexMatch& Match
            ) const;

        [[nodiscard]]
        bool
        Replace(
            _In_ ViewType Text,
            _In_ ViewType Replacement,
            _Inout_ StringType& Output
            ) const;

        [[nodiscard]]
        static SIZE_T
        NextSearchOffset(
            _In_ ViewType Text,
            _In_ const RegexMatch& Match
            ) noexcept;

        template< typename CallbackType >
        [[nodiscard]]
        bool
        ForEachMatch(
            _In_ ViewType Text,
            _Inout_ RegexMatch& Match,
            _In_ CallbackType&& Callback
            ) const
        {
            SIZE_T Offset = 0;

            while ( Offset <= Text.Size() && Search( Text, Match, Offset ) )
            {
                if ( !Callback( static_cast< const RegexMatch& >( Match ) ) )
                {
                    return true;
                }

                Offset = NextSearchOffset( Text, Match );
            }

            return IsCompiled() && !Match.IsOutOfMemory();
        }

    private:
        [[nodiscard]]
        bool
        Execute(
            _In_ ViewType Text,
            _In_ SIZE_T Offset,
            _In_ Internal::RegexMode Mode,
            _Inout_ RegexMatch& Match
            ) const;

        [[nodiscard]]
        bool
        AppendReplacement(
            _In_ ViewType Text,
            _In_ ViewType Replacement,
            _In_ const RegexMatch& Match,
            _Inout_ StringType& Output
            ) const;

        [[nodiscard]]
        ULONG
        ExecuteDfa(
            _In_ ViewType Text,
            _In_ SIZE_T Offset,
            _In_ bool StopAtFirstMatch,
            _Inout_ RegexMatch& Match,
            _Out_ SIZE_T& Restart
            ) const;

        [[nodiscard]]
        SIZE_T
        FindLiteral(
            _In_ ViewType Text,
            _In_ SIZE_T Offset
            ) const noexcept;

        Internal::RegexProgram  Compiled;
        Vector< CharacterType > Literal;
        bool                    LiteralComplete = false;
        RegexError              Error           = RegexError::NotCompiled;
        SIZE_T                  ErrorOffset     = 0;
    };

    using Regex     = BasicRegex< CHAR >;
    using WideRegex = BasicRegex< WCHAR >;

    extern template class BasicRegex< CHAR >;
    extern template class BasicRegex< WCHAR >;
}
