#include "Std/Text/Regex.h"
#include "Crt/Memory/Simd.h"
#include "Std/Algorithm/Sort.h"

namespace Std::Internal
{
    static bool
    IsAsciiLetter(
        _In_ ULONG Value
        ) noexcept
    {
        return ( Value | 0x20 ) - 'a' < 26;
    }

    static bool
    IsDecimalDigit(
        _In_ ULONG Value
        ) noexcept
    {
        return Value - '0' < 10;
    }

    static ULONG
    ToLowerAscii(
        _In_ ULONG Value
        ) noexcept
    {
        return Value - 'A' < 26 ? Value + 0x20 : Value;
    }

    static bool
    IsWordUnit(
        _In_ ULONG Value
        ) noexcept
    {
        return Value < 0x80 && ( IsAsciiLetter( Value ) || IsDecimalDigit( Value ) || Value == '_' );
    }

    static ULONG
    HexadecimalValue(
        _In_ ULONG Value
        ) noexcept
    {
        if ( IsDecimalDigit( Value ) )
        {
            return Value - '0';
        }

        if ( ( Value | 0x20 ) - 'a' < 6 )
        {
            return ( Value | 0x20 ) - 'a' + 10;
        }

        return RegexNoValue;
    }

    static bool
    IsConsuming(
        _In_ RegexOpcode Opcode
        ) noexcept
    {
        return Opcode == RegexOpcode::Character ||
               Opcode == RegexOpcode::CharacterFolded ||
               Opcode == RegexOpcode::Any ||
               Opcode == RegexOpcode::AnyExceptNewline ||
               Opcode == RegexOpcode::Class;
    }

    static bool
    ClassContains(
        _In_ const RegexClass& Class,
        _In_ const RegexRange* Ranges,
        _In_ ULONG Value
        ) noexcept
    {
        bool Contained = false;

        if ( Value < 0x80 )
        {
            Contained = ( ( Class.AsciiBits[ Value >> 5 ] >> ( Value & 31 ) ) & 1 ) != 0;
        }
        else
        {
            const RegexRange* First = Ranges + Class.RangeOffset;
            SIZE_T            Low   = 0;
            SIZE_T            High  = Class.RangeCount;

            while ( Low < High )
            {
                const SIZE_T Middle = Low + ( High - Low ) / 2;

                if ( Value < First[ Middle ].First )
                {
                    High = Middle;
                }
                else if ( Value > First[ Middle ].Last )
                {
                    Low = Middle + 1;
                }
                else
                {
                    Contained = true;
                    break;
                }
            }
        }

        return Contained != Class.Negated;
    }

    static bool
    Consumes(
        _In_ const RegexProgram& Compiled,
        _In_ const RegexInstruction& Instruction,
        _In_ ULONG Value
        ) noexcept
    {
        switch ( Instruction.Opcode )
        {
            case RegexOpcode::Character:
                return Value == Instruction.Argument;

            case RegexOpcode::CharacterFolded:
                return ToLowerAscii( Value ) == Instruction.Argument;

            case RegexOpcode::Any:
                return true;

            case RegexOpcode::AnyExceptNewline:
                return Value != '\n';

            case RegexOpcode::Class:
                return ClassContains( Compiled.Classes[ Instruction.Argument ], Compiled.Ranges.Data(), Value );

            default:
                return false;
        }
    }

    static bool
    AssertionHolds(
        _In_ RegexOpcode Opcode,
        _In_ SIZE_T Position,
        _In_ SIZE_T TextSize,
        _In_ ULONG Previous,
        _In_ ULONG Next
        ) noexcept
    {
        switch ( Opcode )
        {
            case RegexOpcode::AssertTextBegin:
                return Position == 0;

            case RegexOpcode::AssertTextEnd:
                return Position == TextSize;

            case RegexOpcode::AssertLineBegin:
                return Position == 0 || Previous == '\n';

            case RegexOpcode::AssertLineEnd:
                return Position == TextSize || Next == '\n';

            case RegexOpcode::AssertWordBoundary:
                return IsWordUnit( Previous ) != IsWordUnit( Next );

            case RegexOpcode::AssertNotWordBoundary:
                return IsWordUnit( Previous ) == IsWordUnit( Next );

            default:
                return false;
        }
    }

    static VOID
    AddThread(
        _In_ const RegexProgram& Compiled,
        _Inout_ RegexThreadList& List,
        _In_ ULONG Start,
        _Inout_updates_( SlotCount ) SIZE_T* Working,
        _In_ SIZE_T SlotCount,
        _Inout_ SIZE_T* Visited,
        _In_ SIZE_T Generation,
        _Inout_ SIZE_T* Stack,
        _In_ SIZE_T Position,
        _In_ SIZE_T TextSize,
        _In_ ULONG Previous,
        _In_ ULONG Next
        ) noexcept
    {
        constexpr SIZE_T RestoreFlag = static_cast< SIZE_T >( 1 ) << ( sizeof( SIZE_T ) * 8 - 1 );

        const RegexInstruction* Instructions = Compiled.Instructions.Data();
        SIZE_T                  Top          = 0;

        Stack[ 0 ] = Start;
        Stack[ 1 ] = 0;
        Top        = 1;

        while ( Top != 0 )
        {
            Top--;

            const SIZE_T Entry = Stack[ Top * 2 ];
            const SIZE_T Value = Stack[ Top * 2 + 1 ];

            if ( ( Entry & RestoreFlag ) != 0 )
            {
                Working[ Entry & ~RestoreFlag ] = Value;
                continue;
            }

            ULONG ProgramCounter = static_cast< ULONG >( Entry );

            for ( ;; )
            {
                if ( Visited[ ProgramCounter ] == Generation )
                {
                    break;
                }

                Visited[ ProgramCounter ] = Generation;

                const RegexInstruction& Instruction = Instructions[ ProgramCounter ];

                if ( Instruction.Opcode == RegexOpcode::Jump )
                {
                    ProgramCounter += Instruction.Next;
                    continue;
                }

                if ( Instruction.Opcode == RegexOpcode::Split )
                {
                    Stack[ Top * 2 ]     = ProgramCounter + Instruction.Alternate;
                    Stack[ Top * 2 + 1 ] = 0;
                    Top++;

                    ProgramCounter += Instruction.Next;
                    continue;
                }

                if ( Instruction.Opcode == RegexOpcode::Save )
                {
                    if ( Instruction.Argument < SlotCount )
                    {
                        Stack[ Top * 2 ]     = RestoreFlag | Instruction.Argument;
                        Stack[ Top * 2 + 1 ] = Working[ Instruction.Argument ];
                        Top++;

                        Working[ Instruction.Argument ] = Position;
                    }

                    ProgramCounter++;
                    continue;
                }

                if ( Instruction.Opcode == RegexOpcode::Match || IsConsuming( Instruction.Opcode ) )
                {
                    SIZE_T* Slots = List.Slots + static_cast< SIZE_T >( List.Count ) * SlotCount;

                    for ( SIZE_T Slot = 0; Slot < SlotCount; Slot++ )
                    {
                        Slots[ Slot ] = Working[ Slot ];
                    }

                    List.ProgramCounters[ List.Count ] = ProgramCounter;
                    List.Count++;
                    break;
                }

                if ( !AssertionHolds( Instruction.Opcode, Position, TextSize, Previous, Next ) )
                {
                    break;
                }

                ProgramCounter++;
            }
        }
    }

    template< typename CharacterType >
    static ULONG
    DecodeAt(
        _In_reads_( Size ) const CharacterType* Text,
        _In_ SIZE_T Size,
        _In_ SIZE_T Position,
        _Out_ SIZE_T& Width
        ) noexcept
    {
        if constexpr ( sizeof( CharacterType ) == 1 )
        {
            UNREFERENCED_PARAMETER( Size );

            Width = 1;
            return static_cast< UCHAR >( Text[ Position ] );
        }
        else
        {
            const ULONG Unit = static_cast< USHORT >( Text[ Position ] );

            if ( Unit - 0xD800 < 0x400 && Position + 1 < Size )
            {
                const ULONG Low = static_cast< USHORT >( Text[ Position + 1 ] );

                if ( Low - 0xDC00 < 0x400 )
                {
                    Width = 2;
                    return 0x10000 + ( ( Unit - 0xD800 ) << 10 ) + ( Low - 0xDC00 );
                }
            }

            Width = 1;
            return Unit;
        }
    }

    template< typename CharacterType >
    static ULONG
    UnitAt(
        _In_reads_( Size ) const CharacterType* Text,
        _In_ SIZE_T Size,
        _In_ SIZE_T Position
        ) noexcept
    {
        if ( Position >= Size )
        {
            return RegexNoValue;
        }

        if constexpr ( sizeof( CharacterType ) == 1 )
        {
            return static_cast< UCHAR >( Text[ Position ] );
        }
        else
        {
            return static_cast< USHORT >( Text[ Position ] );
        }
    }

    template< typename CharacterType >
    static SIZE_T
    FindUnit(
        _In_reads_( Count ) const CharacterType* Text,
        _In_ ULONG Unit,
        _In_ SIZE_T Count
        ) noexcept
    {
        if constexpr ( sizeof( CharacterType ) == 1 )
        {
            return Crt::FindByte( reinterpret_cast< const UCHAR* >( Text ), static_cast< UCHAR >( Unit ), Count );
        }
        else
        {
            return Crt::FindWideCharacter( Text, static_cast< WCHAR >( Unit ), Count );
        }
    }
}

namespace Std::Internal
{
    static volatile LONG RegexIdentityCounter;

    static ULONG
    NextRegexIdentity(
        VOID
        ) noexcept
    {
        LONG Identity = 0;

        while ( Identity == 0 )
        {
            Identity = InterlockedIncrement( &RegexIdentityCounter );
        }

        return static_cast< ULONG >( Identity );
    }

    static ULONG
    HashDfaList(
        _In_reads_( Count ) const ULONG* List,
        _In_ SIZE_T Count,
        _In_ UCHAR Flags
        ) noexcept
    {
        ULONG Hash = 2166136261UL ^ Flags;

        for ( SIZE_T Index = 0; Index < Count; Index++ )
        {
            Hash = ( Hash ^ List[ Index ] ) * 16777619UL;
        }

        return Hash;
    }

    static bool
    DfaClosure(
        _In_ const RegexProgram& Compiled,
        _Inout_ RegexDfaCache& Cache,
        _In_ ULONG Start
        ) noexcept
    {
        const RegexInstruction* Instructions = Compiled.Instructions.Data();
        PULONG                  Visited      = Cache.Visited.Data();
        PULONG                  Stack        = Cache.Stack.Data();
        ULONG                   Top          = 0;

        Stack[ Top++ ] = Start;

        while ( Top != 0 )
        {
            ULONG ProgramCounter = Stack[ --Top ];

            for ( ;; )
            {
                if ( Visited[ ProgramCounter ] == Cache.Generation )
                {
                    break;
                }

                Visited[ ProgramCounter ] = Cache.Generation;

                const RegexInstruction& Instruction = Instructions[ ProgramCounter ];

                if ( Instruction.Opcode == RegexOpcode::Jump )
                {
                    ProgramCounter += Instruction.Next;
                    continue;
                }

                if ( Instruction.Opcode == RegexOpcode::Split )
                {
                    Stack[ Top++ ]  = ProgramCounter + Instruction.Alternate;
                    ProgramCounter += Instruction.Next;
                    continue;
                }

                if ( Instruction.Opcode == RegexOpcode::Save )
                {
                    ProgramCounter++;
                    continue;
                }

                if ( !Cache.Scratch.PushBack( ProgramCounter ) )
                {
                    return false;
                }

                break;
            }
        }

        return true;
    }

    static VOID
    NextDfaGeneration(
        _Inout_ RegexDfaCache& Cache
        ) noexcept
    {
        Cache.Generation++;

        if ( Cache.Generation == 0 )
        {
            for ( ULONG& Mark : Cache.Visited )
            {
                Mark = 0;
            }

            Cache.Generation = 1;
        }
    }

    static bool
    RebuildDfaTable(
        _Inout_ RegexDfaCache& Cache,
        _In_ SIZE_T Size
        ) noexcept
    {
        Vector< ULONG > Table;

        if ( !Table.Resize( Size ) )
        {
            return false;
        }

        const SIZE_T Mask = Size - 1;

        for ( SIZE_T State = 0; State < Cache.States.Size(); State++ )
        {
            SIZE_T Slot = Cache.States[ State ].Hash & Mask;

            while ( Table[ Slot ] != 0 )
            {
                Slot = ( Slot + 1 ) & Mask;
            }

            Table[ Slot ] = static_cast< ULONG >( State + 1 );
        }

        Cache.Table = Std::Move( Table );

        return true;
    }

    static ULONG
    AddDfaState(
        _In_ const RegexProgram& Compiled,
        _Inout_ RegexDfaCache& Cache,
        _In_ UCHAR Flags
        ) noexcept
    {
        SIZE_T Count = Cache.Scratch.Size();

        for ( SIZE_T Index = 0; Index < Count; Index++ )
        {
            if ( Compiled.Instructions[ Cache.Scratch[ Index ] ].Opcode == RegexOpcode::Match )
            {
                Count  = Index + 1;
                Flags |= RegexDfaMatch;
                break;
            }
        }

        if ( Count == 0 && ( Flags & RegexDfaOpen ) == 0 )
        {
            return RegexDfaDead;
        }

        if ( ( Flags & RegexDfaOpen ) == 0 )
        {
            Flags &= static_cast< UCHAR >( ~RegexDfaFresh );
        }

        const ULONG  Hash = HashDfaList( Cache.Scratch.Data(), Count, Flags );
        const SIZE_T Mask = Cache.Table.Size() - 1;
        SIZE_T       Slot = Hash & Mask;

        for ( ;; Slot = ( Slot + 1 ) & Mask )
        {
            const ULONG Entry = Cache.Table[ Slot ];

            if ( Entry == 0 )
            {
                break;
            }

            const RegexDfaState& State = Cache.States[ Entry - 1 ];

            if ( State.Hash != Hash || State.Flags != Flags || State.ListCount != Count )
            {
                continue;
            }

            bool Same = true;

            for ( SIZE_T Index = 0; Same && Index < Count; Index++ )
            {
                Same = Cache.Lists[ State.ListOffset + Index ] == Cache.Scratch[ Index ];
            }

            if ( Same )
            {
                return Entry - 1;
            }
        }

        if ( Cache.States.Size() >= RegexMaximumDfaStates )
        {
            return RegexDfaUnknown;
        }

        const ULONG         Identifier = static_cast< ULONG >( Cache.States.Size() );
        const RegexDfaState State =
            { static_cast< ULONG >( Cache.Lists.Size() ), static_cast< ULONG >( Count ), Hash, Flags };
        const SIZE_T Classes = Compiled.ByteClassCount;

        if (
            !Cache.States.PushBack( State )                                 ||
            !Cache.Lists.Reserve( Cache.Lists.Size() + Count )              ||
            !Cache.Transitions.Resize( Cache.Transitions.Size() + Classes )
           )
        {
            return RegexDfaUnknown;
        }

        for ( SIZE_T Index = 0; Index < Count; Index++ )
        {
            static_cast< VOID >( Cache.Lists.PushBack( Cache.Scratch[ Index ] ) );
        }

        for ( SIZE_T Index = 0; Index < Classes; Index++ )
        {
            Cache.Transitions[ static_cast< SIZE_T >( Identifier ) * Classes + Index ] = RegexDfaUnknown;
        }

        Cache.Table[ Slot ] = Identifier + 1;

        if ( Cache.States.Size() * 2 > Cache.Table.Size() && !RebuildDfaTable( Cache, Cache.Table.Size() * 2 ) )
        {
            return RegexDfaUnknown;
        }

        return Identifier;
    }

    static ULONG
    DfaStep(
        _In_ const RegexProgram& Compiled,
        _Inout_ RegexDfaCache& Cache,
        _In_ ULONG From,
        _In_ ULONG Value
        ) noexcept
    {
        const RegexDfaState State = Cache.States[ From ];

        NextDfaGeneration( Cache );
        Cache.Scratch.Clear();

        for ( ULONG Index = 0; Index < State.ListCount; Index++ )
        {
            const ULONG             ProgramCounter = Cache.Lists[ State.ListOffset + Index ];
            const RegexInstruction& Instruction    = Compiled.Instructions[ ProgramCounter ];

            if ( Instruction.Opcode == RegexOpcode::Match )
            {
                break;
            }

            if ( Consumes( Compiled, Instruction, Value ) && !DfaClosure( Compiled, Cache, ProgramCounter + 1 ) )
            {
                return RegexDfaUnknown;
            }
        }

        UCHAR Flags = Cache.Scratch.IsEmpty() ? RegexDfaFresh : 0;

        if ( ( State.Flags & RegexDfaOpen ) != 0 && ( State.Flags & RegexDfaMatch ) == 0 )
        {
            Flags |= RegexDfaOpen;

            if ( !DfaClosure( Compiled, Cache, 0 ) )
            {
                return RegexDfaUnknown;
            }
        }

        return AddDfaState( Compiled, Cache, Flags );
    }
}

Std::Internal::RegexBuilder::RegexBuilder(
    _In_reads_( PatternLength ) const ULONG* PatternCodePoints,
    _In_ SIZE_T PatternLength,
    _In_ RegexOptions BuildOptions,
    _Inout_ RegexProgram& Output
    ) noexcept :
    Pattern( PatternCodePoints ),
    Length( PatternLength ),
    Index( 0 ),
    ErrorPosition( 0 ),
    Options( BuildOptions ),
    Program( Output ),
    LastAtom( RegexNoValue )
{
}

Std::RegexError
Std::Internal::RegexBuilder::Build(
    VOID
    )
{
    Program.Instructions.Clear();
    Program.Classes.Clear();
    Program.Ranges.Clear();
    Program.CaptureCount = 1;
    Program.ThreadLimit  = 0;
    Program.Prefix.Clear();
    Program.FirstUnit     = RegexNoValue;
    Program.AnchoredStart = false;
    Program.LiteralOnly   = false;

    RegexError Status = Emit( RegexOpcode::Save, 0 );

    if ( Status != RegexError::None )
    {
        return Status;
    }

    if ( !Frames.PushBack( RegexFrame{ 1, 1, RegexNoValue, RegexNoValue } ) )
    {
        return RegexError::OutOfMemory;
    }

    while ( Index < Length )
    {
        const SIZE_T TokenStart = Index;
        const ULONG  Current    = Pattern[ Index ];

        switch ( Current )
        {
            case '(':
                Status = OpenGroup();
                break;

            case ')':
                Status = CloseGroup();
                break;

            case '|':
                Status = AddAlternative();
                break;

            case '*':
                Index++;
                Status = ParseQuantifier( 0, RegexNoValue );
                break;

            case '+':
                Index++;
                Status = ParseQuantifier( 1, RegexNoValue );
                break;

            case '?':
                Index++;
                Status = ParseQuantifier( 0, 1 );
                break;

            case '{':
                Status = ParseBraces();
                break;

            case '^':
                Index++;
                LastAtom = RegexNoValue;
                Status   = Emit(
                    HasOption( RegexOptions::Multiline ) ? RegexOpcode::AssertLineBegin : RegexOpcode::AssertTextBegin
                );
                break;

            case '$':
                Index++;
                LastAtom = RegexNoValue;
                Status   = Emit(
                    HasOption( RegexOptions::Multiline ) ? RegexOpcode::AssertLineEnd : RegexOpcode::AssertTextEnd
                );
                break;

            case '.':
                Index++;
                LastAtom = NextInstruction();
                Status   = Emit( HasOption( RegexOptions::DotAll ) ? RegexOpcode::Any : RegexOpcode::AnyExceptNewline );
                break;

            case '[':
                Status = ParseClass();
                break;

            case '\\':
                Status = ParseEscape();
                break;

            default:
                Index++;
                Status = EmitLiteral( Current );
                break;
        }

        if ( Status != RegexError::None )
        {
            if ( ErrorPosition == 0 )
            {
                ErrorPosition = TokenStart;
            }

            return Status;
        }
    }

    return Finish();
}

Std::RegexError
Std::Internal::RegexBuilder::Emit(
    _In_ RegexOpcode Opcode,
    _In_ ULONG Argument,
    _In_ LONG Next,
    _In_ LONG Alternate
    )
{
    if ( Program.Instructions.Size() >= RegexMaximumInstructions )
    {
        return RegexError::TooComplex;
    }

    if ( !Program.Instructions.PushBack( RegexInstruction{ Opcode, Argument, Next, Alternate } ) )
    {
        return RegexError::OutOfMemory;
    }

    return RegexError::None;
}

Std::RegexError
Std::Internal::RegexBuilder::EmitLiteral(
    _In_ ULONG CodePoint
    )
{
    LastAtom = NextInstruction();

    if ( HasOption( RegexOptions::IgnoreCase ) && IsAsciiLetter( CodePoint ) )
    {
        return Emit( RegexOpcode::CharacterFolded, ToLowerAscii( CodePoint ) );
    }

    return Emit( RegexOpcode::Character, CodePoint );
}

Std::RegexError
Std::Internal::RegexBuilder::AppendInstructions(
    _In_reads_( Count ) const RegexInstruction* Instructions,
    _In_ SIZE_T Count
    )
{
    for ( SIZE_T Offset = 0; Offset < Count; Offset++ )
    {
        if ( !Program.Instructions.PushBack( Instructions[ Offset ] ) )
        {
            return RegexError::OutOfMemory;
        }
    }

    return RegexError::None;
}

Std::RegexError
Std::Internal::RegexBuilder::OpenGroup(
    VOID
    )
{
    bool Capturing = true;

    if ( Index + 1 < Length && Pattern[ Index + 1 ] == '?' )
    {
        if ( Index + 2 >= Length || Pattern[ Index + 2 ] != ':' )
        {
            return RegexError::Unsupported;
        }

        Capturing  = false;
        Index     += 3;
    }
    else
    {
        Index++;
    }

    if ( Frames.Size() >= RegexMaximumNesting )
    {
        return RegexError::TooComplex;
    }

    RegexFrame Frame = { NextInstruction(), NextInstruction(), RegexNoValue, RegexNoValue };

    if ( Capturing )
    {
        if ( Program.CaptureCount >= RegexMaximumGroups )
        {
            return RegexError::TooComplex;
        }

        Frame.CaptureIndex = Program.CaptureCount++;

        const RegexError Status = Emit( RegexOpcode::Save, Frame.CaptureIndex * 2 );

        if ( Status != RegexError::None )
        {
            return Status;
        }

        Frame.AlternativeStart = NextInstruction();
    }

    if ( !Frames.PushBack( Frame ) )
    {
        return RegexError::OutOfMemory;
    }

    LastAtom = RegexNoValue;

    return RegexError::None;
}

Std::RegexError
Std::Internal::RegexBuilder::CloseGroup(
    VOID
    )
{
    if ( Frames.Size() <= 1 )
    {
        return RegexError::UnmatchedParenthesis;
    }

    const RegexFrame Frame = Frames.Back();

    PatchJumps( Frame.PendingJump, NextInstruction() );

    if ( Frame.CaptureIndex != RegexNoValue )
    {
        const RegexError Status = Emit( RegexOpcode::Save, Frame.CaptureIndex * 2 + 1 );

        if ( Status != RegexError::None )
        {
            return Status;
        }
    }

    Frames.PopBack();

    LastAtom = Frame.GroupStart;
    Index++;

    return RegexError::None;
}

Std::RegexError
Std::Internal::RegexBuilder::AddAlternative(
    VOID
    )
{
    if ( Program.Instructions.Size() + 2 > RegexMaximumInstructions )
    {
        return RegexError::TooComplex;
    }

    const ULONG Start = Frames.Back().AlternativeStart;

    if ( !Program.Instructions.Insert( Start, RegexInstruction{ RegexOpcode::Split, 0, 1, 0 } ) )
    {
        return RegexError::OutOfMemory;
    }

    const RegexError Status = Emit( RegexOpcode::Jump, Frames.Back().PendingJump );

    if ( Status != RegexError::None )
    {
        return Status;
    }

    RegexFrame& Frame = Frames.Back();

    Frame.PendingJump                       = NextInstruction() - 1;
    Program.Instructions[ Start ].Alternate = static_cast< LONG >( NextInstruction() - Start );
    Frame.AlternativeStart                  = NextInstruction();
    LastAtom                                = RegexNoValue;

    Index++;

    return RegexError::None;
}

VOID
Std::Internal::RegexBuilder::PatchJumps(
    _In_ ULONG Head,
    _In_ ULONG Target
    ) noexcept
{
    ULONG Current = Head;

    while ( Current != RegexNoValue )
    {
        RegexInstruction& Jump     = Program.Instructions[ Current ];
        const ULONG       Previous = Jump.Argument;

        Jump.Argument = 0;
        Jump.Next     = static_cast< LONG >( Target ) - static_cast< LONG >( Current );
        Current       = Previous;
    }
}

Std::RegexError
Std::Internal::RegexBuilder::ParseQuantifier(
    _In_ ULONG Minimum,
    _In_ ULONG Maximum
    )
{
    bool Lazy = false;

    if ( Index < Length && Pattern[ Index ] == '?' )
    {
        Lazy = true;
        Index++;
    }
    else if ( Index < Length && Pattern[ Index ] == '+' )
    {
        ErrorPosition = Index;
        return RegexError::Unsupported;
    }

    return Repeat( Minimum, Maximum, Lazy );
}

Std::RegexError
Std::Internal::RegexBuilder::ParseBraces(
    VOID
    )
{
    SIZE_T Cursor  = Index + 1;
    ULONG  Minimum = 0;
    ULONG  Maximum = 0;
    SIZE_T Digits  = 0;

    while ( Cursor < Length && IsDecimalDigit( Pattern[ Cursor ] ) )
    {
        Minimum = Minimum > RegexMaximumRepeat ? Minimum : Minimum * 10 + ( Pattern[ Cursor ] - '0' );
        Digits++;
        Cursor++;
    }

    bool Valid = Digits != 0 && Cursor < Length;

    if ( Valid && Pattern[ Cursor ] == '}' )
    {
        Maximum = Minimum;
    }
    else if ( Valid && Pattern[ Cursor ] == ',' )
    {
        Cursor++;
        Digits = 0;

        while ( Cursor < Length && IsDecimalDigit( Pattern[ Cursor ] ) )
        {
            Maximum = Maximum > RegexMaximumRepeat ? Maximum : Maximum * 10 + ( Pattern[ Cursor ] - '0' );
            Digits++;
            Cursor++;
        }

        if ( Digits == 0 )
        {
            Maximum = RegexNoValue;
        }

        Valid = Cursor < Length && Pattern[ Cursor ] == '}';
    }
    else
    {
        Valid = false;
    }

    if ( !Valid )
    {
        Index++;
        return EmitLiteral( '{' );
    }

    if ( Minimum > RegexMaximumRepeat || ( Maximum != RegexNoValue && Maximum > RegexMaximumRepeat ) )
    {
        return RegexError::RepeatTooLarge;
    }

    if ( Maximum != RegexNoValue && Minimum > Maximum )
    {
        return RegexError::InvalidRange;
    }

    Index = Cursor + 1;

    return ParseQuantifier( Minimum, Maximum );
}

Std::RegexError
Std::Internal::RegexBuilder::Repeat(
    _In_ ULONG Minimum,
    _In_ ULONG Maximum,
    _In_ bool Lazy
    )
{
    if ( LastAtom == RegexNoValue )
    {
        return RegexError::NothingToRepeat;
    }

    const ULONG  Start      = LastAtom;
    const SIZE_T BodyLength = Program.Instructions.Size() - Start;

    LastAtom = RegexNoValue;

    if ( BodyLength == 0 )
    {
        return RegexError::None;
    }

    ULONG64 NewLength = 0;

    if ( Maximum == RegexNoValue )
    {
        NewLength = Minimum == 0 ? BodyLength + 2 : static_cast< ULONG64 >( BodyLength ) * Minimum + 1;
    }
    else
    {
        NewLength = static_cast< ULONG64 >( BodyLength ) * Minimum +
                    static_cast< ULONG64 >( Maximum - Minimum ) * ( BodyLength + 1 );
    }

    if ( Start + NewLength > RegexMaximumInstructions )
    {
        return RegexError::TooComplex;
    }

    Vector< RegexInstruction > Body;

    if (
        !Body.Assign( Program.Instructions.Data() + Start, BodyLength )             ||
        !Program.Instructions.Resize( Start )                                       ||
        !Program.Instructions.Reserve( static_cast< SIZE_T >( Start + NewLength ) )
       )
    {
        return RegexError::OutOfMemory;
    }

    const LONG BodySize = static_cast< LONG >( BodyLength );
    RegexError Status   = RegexError::None;

    if ( Maximum == RegexNoValue && Minimum == 0 )
    {
        const ULONG SplitIndex = NextInstruction();

        Status = Emit( RegexOpcode::Split, 0, Lazy ? BodySize + 2 : 1, Lazy ? 1 : BodySize + 2 );

        if ( Status == RegexError::None )
        {
            Status = AppendInstructions( Body.Data(), BodyLength );
        }

        if ( Status == RegexError::None )
        {
            Status = Emit(
                RegexOpcode::Jump,
                0,
                static_cast< LONG >( SplitIndex ) - static_cast< LONG >( NextInstruction() )
            );
        }

        return Status;
    }

    if ( Maximum == RegexNoValue )
    {
        for ( ULONG Copy = 1; Copy < Minimum && Status == RegexError::None; Copy++ )
        {
            Status = AppendInstructions( Body.Data(), BodyLength );
        }

        const ULONG LoopStart = NextInstruction();

        if ( Status == RegexError::None )
        {
            Status = AppendInstructions( Body.Data(), BodyLength );
        }

        if ( Status == RegexError::None )
        {
            const LONG Back = static_cast< LONG >( LoopStart ) - static_cast< LONG >( NextInstruction() );

            Status = Emit( RegexOpcode::Split, 0, Lazy ? 1 : Back, Lazy ? Back : 1 );
        }

        return Status;
    }

    for ( ULONG Copy = 0; Copy < Minimum && Status == RegexError::None; Copy++ )
    {
        Status = AppendInstructions( Body.Data(), BodyLength );
    }

    const ULONG Optional = Maximum - Minimum;
    const ULONG End      = NextInstruction() + Optional * ( static_cast< ULONG >( BodyLength ) + 1 );

    for ( ULONG Copy = 0; Copy < Optional && Status == RegexError::None; Copy++ )
    {
        const LONG Skip = static_cast< LONG >( End - NextInstruction() );

        Status = Emit( RegexOpcode::Split, 0, Lazy ? Skip : 1, Lazy ? 1 : Skip );

        if ( Status == RegexError::None )
        {
            Status = AppendInstructions( Body.Data(), BodyLength );
        }
    }

    return Status;
}

Std::RegexError
Std::Internal::RegexBuilder::ParseHexadecimal(
    _In_ SIZE_T MinimumDigits,
    _In_ SIZE_T MaximumDigits,
    _Out_ ULONG& Value
    )
{
    SIZE_T Digits = 0;

    Value = 0;

    while ( Digits < MaximumDigits && Index < Length && HexadecimalValue( Pattern[ Index ] ) != RegexNoValue )
    {
        Value = Value * 16 + HexadecimalValue( Pattern[ Index ] );
        Digits++;
        Index++;
    }

    if ( Digits < MinimumDigits || Value > RegexMaximumCodePoint )
    {
        return RegexError::InvalidEscape;
    }

    return RegexError::None;
}

Std::RegexError
Std::Internal::RegexBuilder::ParseLiteralEscape(
    _Out_ ULONG& Value
    )
{
    const ULONG Escape = Pattern[ Index ];

    Value = 0;
    Index++;

    switch ( Escape )
    {
        case 'n':
            Value = '\n';
            return RegexError::None;

        case 'r':
            Value = '\r';
            return RegexError::None;

        case 't':
            Value = '\t';
            return RegexError::None;

        case 'f':
            Value = '\f';
            return RegexError::None;

        case 'v':
            Value = '\v';
            return RegexError::None;

        case '0':
            Value = 0;
            return RegexError::None;

        case 'x':
            if ( Index < Length && Pattern[ Index ] == '{' )
            {
                Index++;

                const RegexError Status = ParseHexadecimal( 1, 6, Value );

                if ( Status != RegexError::None || Index >= Length || Pattern[ Index ] != '}' )
                {
                    return RegexError::InvalidEscape;
                }

                Index++;
                return RegexError::None;
            }

            return ParseHexadecimal( 2, 2, Value );

        case 'u':
            return ParseHexadecimal( 4, 4, Value );

        default:
            break;
    }

    if ( Escape >= '1' && Escape <= '9' )
    {
        return RegexError::Unsupported;
    }

    if ( IsAsciiLetter( Escape ) || IsDecimalDigit( Escape ) )
    {
        return RegexError::InvalidEscape;
    }

    Value = Escape;

    return RegexError::None;
}

Std::RegexError
Std::Internal::RegexBuilder::ParseEscape(
    VOID
    )
{
    if ( Index + 1 >= Length )
    {
        return RegexError::InvalidEscape;
    }

    Index++;

    const ULONG Escape = Pattern[ Index ];

    switch ( Escape )
    {
        case 'd':
        case 'D':
        case 'w':
        case 'W':
        case 's':
        case 'S':
        {
            Index++;
            PendingRanges.Clear();

            const RegexError Status = AddShorthand( ToLowerAscii( Escape ) );

            if ( Status != RegexError::None )
            {
                return Status;
            }

            return CommitClass( Escape != ToLowerAscii( Escape ) );
        }

        case 'b':
        case 'B':
        case 'A':
        case 'z':
            Index++;
            LastAtom = RegexNoValue;

            if ( Escape == 'b' )
            {
                return Emit( RegexOpcode::AssertWordBoundary );
            }

            if ( Escape == 'B' )
            {
                return Emit( RegexOpcode::AssertNotWordBoundary );
            }

            return Emit( Escape == 'A' ? RegexOpcode::AssertTextBegin : RegexOpcode::AssertTextEnd );

        default:
            break;
    }

    ULONG            Value  = 0;
    const RegexError Status = ParseLiteralEscape( Value );

    if ( Status != RegexError::None )
    {
        return Status;
    }

    return EmitLiteral( Value );
}

Std::RegexError
Std::Internal::RegexBuilder::ParseClassAtom(
    _Out_ ULONG& Value,
    _Out_ ULONG& Shorthand
    )
{
    Value     = 0;
    Shorthand = RegexNoValue;

    if ( Pattern[ Index ] != '\\' )
    {
        Value = Pattern[ Index ];
        Index++;

        return RegexError::None;
    }

    if ( Index + 1 >= Length )
    {
        return RegexError::MissingBracket;
    }

    Index++;

    const ULONG Escape = Pattern[ Index ];

    switch ( Escape )
    {
        case 'd':
        case 'D':
        case 'w':
        case 'W':
        case 's':
        case 'S':
            Shorthand = Escape;
            Index++;
            return RegexError::None;

        case 'b':
            Value = '\b';
            Index++;
            return RegexError::None;

        default:
            return ParseLiteralEscape( Value );
    }
}

Std::RegexError
Std::Internal::RegexBuilder::AddRange(
    _In_ ULONG First,
    _In_ ULONG Last
    )
{
    if ( !PendingRanges.PushBack( RegexRange{ First, Last } ) )
    {
        return RegexError::OutOfMemory;
    }

    return RegexError::None;
}

Std::RegexError
Std::Internal::RegexBuilder::AddShorthand(
    _In_ ULONG Shorthand
    )
{
    static constexpr RegexRange Digits[]     = { { '0', '9' } };
    static constexpr RegexRange Word[]       = { { '0', '9' }, { 'A', 'Z' }, { '_', '_' }, { 'a', 'z' } };
    static constexpr RegexRange Whitespace[] = { { '\t', '\r' }, { ' ', ' ' } };

    const RegexRange* Base  = Digits;
    SIZE_T            Count = 1;

    if ( ToLowerAscii( Shorthand ) == 'w' )
    {
        Base  = Word;
        Count = sizeof( Word ) / sizeof( Word[ 0 ] );
    }
    else if ( ToLowerAscii( Shorthand ) == 's' )
    {
        Base  = Whitespace;
        Count = sizeof( Whitespace ) / sizeof( Whitespace[ 0 ] );
    }

    if ( Shorthand == ToLowerAscii( Shorthand ) )
    {
        for ( SIZE_T Range = 0; Range < Count; Range++ )
        {
            const RegexError Status = AddRange( Base[ Range ].First, Base[ Range ].Last );

            if ( Status != RegexError::None )
            {
                return Status;
            }
        }

        return RegexError::None;
    }

    ULONG Next = 0;

    for ( SIZE_T Range = 0; Range < Count; Range++ )
    {
        if ( Base[ Range ].First > Next )
        {
            const RegexError Status = AddRange( Next, Base[ Range ].First - 1 );

            if ( Status != RegexError::None )
            {
                return Status;
            }
        }

        Next = Base[ Range ].Last + 1;
    }

    return AddRange( Next, RegexMaximumCodePoint );
}

Std::RegexError
Std::Internal::RegexBuilder::ParseClass(
    VOID
    )
{
    const SIZE_T ClassStart = Index;
    bool         Negated    = false;
    bool         First      = true;

    Index++;
    PendingRanges.Clear();

    if ( Index < Length && Pattern[ Index ] == '^' )
    {
        Negated = true;
        Index++;
    }

    for ( ;; )
    {
        if ( Index >= Length )
        {
            ErrorPosition = ClassStart;
            return RegexError::MissingBracket;
        }

        if ( Pattern[ Index ] == ']' && !First )
        {
            Index++;
            break;
        }

        First = false;

        const SIZE_T AtomStart = Index;
        ULONG        Low       = 0;
        ULONG        Shorthand = RegexNoValue;
        RegexError   Status    = ParseClassAtom( Low, Shorthand );

        if ( Status != RegexError::None )
        {
            ErrorPosition = Status == RegexError::MissingBracket ? ClassStart : AtomStart;
            return Status;
        }

        if ( Shorthand != RegexNoValue )
        {
            Status = AddShorthand( Shorthand );
        }
        else if ( Index + 1 < Length && Pattern[ Index ] == '-' && Pattern[ Index + 1 ] != ']' )
        {
            Index++;

            ULONG High          = 0;
            ULONG HighShorthand = RegexNoValue;

            Status = ParseClassAtom( High, HighShorthand );

            if ( Status == RegexError::None && ( HighShorthand != RegexNoValue || Low > High ) )
            {
                Status = RegexError::InvalidRange;
            }

            if ( Status == RegexError::None )
            {
                Status = AddRange( Low, High );
            }
        }
        else
        {
            Status = AddRange( Low, Low );
        }

        if ( Status != RegexError::None )
        {
            ErrorPosition = AtomStart;
            return Status;
        }
    }

    return CommitClass( Negated );
}

Std::RegexError
Std::Internal::RegexBuilder::CommitClass(
    _In_ bool Negated
    )
{
    if ( HasOption( RegexOptions::IgnoreCase ) )
    {
        const SIZE_T Count = PendingRanges.Size();

        for ( SIZE_T Range = 0; Range < Count; Range++ )
        {
            const RegexRange Current  = PendingRanges[ Range ];
            const ULONG      Upper    = Current.First > 'A' ? Current.First : 'A';
            const ULONG      Lower    = Current.First > 'a' ? Current.First : 'a';
            const ULONG      UpperEnd = Current.Last < 'Z' ? Current.Last : 'Z';
            const ULONG      LowerEnd = Current.Last < 'z' ? Current.Last : 'z';
            RegexError       Status   = RegexError::None;

            if ( Upper <= UpperEnd )
            {
                Status = AddRange( Upper + 0x20, UpperEnd + 0x20 );
            }

            if ( Status == RegexError::None && Lower <= LowerEnd )
            {
                Status = AddRange( Lower - 0x20, LowerEnd - 0x20 );
            }

            if ( Status != RegexError::None )
            {
                return Status;
            }
        }
    }

    Sort(
        PendingRanges.begin(),
        PendingRanges.end(),
        []( _In_ const RegexRange& Left, _In_ const RegexRange& Right )
        {
            return Left.First < Right.First;
        }
    );

    RegexClass Class = {};

    Class.RangeOffset = static_cast< ULONG >( Program.Ranges.Size() );
    Class.Negated     = Negated;

    for ( SIZE_T Range = 0; Range < PendingRanges.Size(); Range++ )
    {
        const RegexRange Current = PendingRanges[ Range ];

        if ( Class.RangeCount != 0 && Current.First <= Program.Ranges.Back().Last + 1 )
        {
            if ( Current.Last > Program.Ranges.Back().Last )
            {
                Program.Ranges.Back().Last = Current.Last;
            }

            continue;
        }

        if ( !Program.Ranges.PushBack( Current ) )
        {
            return RegexError::OutOfMemory;
        }

        Class.RangeCount++;
    }

    for ( ULONG Range = 0; Range < Class.RangeCount; Range++ )
    {
        const RegexRange& Current = Program.Ranges[ Class.RangeOffset + Range ];

        for ( ULONG Value = Current.First; Value <= Current.Last && Value < 0x80; Value++ )
        {
            Class.AsciiBits[ Value >> 5 ] |= 1UL << ( Value & 31 );
        }
    }

    const ULONG ClassIndex = static_cast< ULONG >( Program.Classes.Size() );

    if ( !Program.Classes.PushBack( Class ) )
    {
        return RegexError::OutOfMemory;
    }

    LastAtom = NextInstruction();

    return Emit( RegexOpcode::Class, ClassIndex );
}

Std::RegexError
Std::Internal::RegexBuilder::Finish(
    VOID
    )
{
    if ( Frames.Size() > 1 )
    {
        ErrorPosition = Length;
        return RegexError::MissingParenthesis;
    }

    PatchJumps( Frames[ 0 ].PendingJump, NextInstruction() );

    RegexError Status = Emit( RegexOpcode::Save, 1 );

    if ( Status == RegexError::None )
    {
        Status = Emit( RegexOpcode::Match );
    }

    if ( Status != RegexError::None )
    {
        ErrorPosition = Length;
        return Status;
    }

    for ( const RegexInstruction& Instruction : Program.Instructions )
    {
        if ( Instruction.Opcode == RegexOpcode::Match || IsConsuming( Instruction.Opcode ) )
        {
            Program.ThreadLimit++;
        }
    }

    if ( static_cast< ULONG64 >( Program.ThreadLimit ) * Program.CaptureCount * 2 > RegexMaximumThreadSlots )
    {
        ErrorPosition = 0;
        return RegexError::TooComplex;
    }

    Analyze();

    return RegexError::None;
}

VOID
Std::Internal::RegexBuilder::Analyze(
    VOID
    )
{
    const SIZE_T Count = Program.Instructions.Size();

    Program.AnchoredStart = Count > 1 && Program.Instructions[ 1 ].Opcode == RegexOpcode::AssertTextBegin;

    UCHAR Boundaries[ 257 ] = {};
    bool  Eligible          = Count < 0x10000;

    auto Mark = [ & ]( _In_ ULONG First, _In_ ULONG End )
    {
        if ( First < 256 )
        {
            Boundaries[ First ] = 1;
        }

        if ( End < 256 )
        {
            Boundaries[ End ] = 1;
        }
    };

    for ( const RegexInstruction& Instruction : Program.Instructions )
    {
        switch ( Instruction.Opcode )
        {
            case RegexOpcode::Character:
                Mark( Instruction.Argument, Instruction.Argument + 1 );
                break;

            case RegexOpcode::CharacterFolded:
                Mark( Instruction.Argument, Instruction.Argument + 1 );
                Mark( Instruction.Argument - 0x20, Instruction.Argument - 0x1F );
                break;

            case RegexOpcode::AnyExceptNewline:
                Mark( '\n', '\n' + 1 );
                break;

            case RegexOpcode::Class:
            {
                const RegexClass& Class = Program.Classes[ Instruction.Argument ];

                for ( ULONG Range = 0; Range < Class.RangeCount; Range++ )
                {
                    Mark(
                        Program.Ranges[ Class.RangeOffset + Range ].First,
                        Program.Ranges[ Class.RangeOffset + Range ].Last + 1
                    );
                }

                break;
            }

            case RegexOpcode::AssertTextBegin:
            case RegexOpcode::AssertTextEnd:
            case RegexOpcode::AssertLineBegin:
            case RegexOpcode::AssertLineEnd:
            case RegexOpcode::AssertWordBoundary:
            case RegexOpcode::AssertNotWordBoundary:
                Eligible = false;
                break;

            default:
                break;
        }
    }

    ULONG ClassIdentifier = 0;

    for ( ULONG Value = 0; Value < 256; Value++ )
    {
        if ( Value != 0 && Boundaries[ Value ] != 0 )
        {
            ClassIdentifier++;
        }

        if ( Value == 0 || Boundaries[ Value ] != 0 )
        {
            Program.ClassRepresentatives[ ClassIdentifier ] = static_cast< UCHAR >( Value );
        }

        Program.ByteClasses[ Value ] = static_cast< UCHAR >( ClassIdentifier );
    }

    Program.ByteClassCount = ClassIdentifier + 1;
    Program.DfaEligible    = Eligible;

    bool Assertions = false;
    bool Complete   = false;

    for ( SIZE_T ProgramCounter = 0; ProgramCounter < Count; ProgramCounter++ )
    {
        const RegexInstruction& Instruction = Program.Instructions[ ProgramCounter ];

        if ( Instruction.Opcode == RegexOpcode::Character )
        {
            if ( !Program.Prefix.PushBack( Instruction.Argument ) )
            {
                Program.Prefix.Clear();
                break;
            }

            continue;
        }

        if ( Instruction.Opcode == RegexOpcode::Save )
        {
            continue;
        }

        if ( Instruction.Opcode == RegexOpcode::Match )
        {
            Complete = true;
            break;
        }

        if (
            IsConsuming( Instruction.Opcode )        ||
            Instruction.Opcode == RegexOpcode::Split ||
            Instruction.Opcode == RegexOpcode::Jump
           )
        {
            break;
        }

        Assertions = true;
    }

    Program.LiteralOnly = Complete && !Assertions && Program.CaptureCount == 1;

    Vector< UCHAR > Seen;
    Vector< ULONG > Pending;

    if ( !Seen.Resize( Count ) || !Pending.PushBack( 0 ) )
    {
        return;
    }

    ULONG Candidate = RegexNoValue;
    bool  Valid     = true;

    while ( Valid && !Pending.IsEmpty() )
    {
        const ULONG ProgramCounter = Pending.Back();

        Pending.PopBack();

        if ( Seen[ ProgramCounter ] != 0 )
        {
            continue;
        }

        Seen[ ProgramCounter ] = 1;

        const RegexInstruction& Instruction = Program.Instructions[ ProgramCounter ];

        switch ( Instruction.Opcode )
        {
            case RegexOpcode::Jump:
                Valid = Pending.PushBack( ProgramCounter + Instruction.Next );
                break;

            case RegexOpcode::Split:
                Valid = Pending.PushBack( ProgramCounter + Instruction.Next ) &&
                        Pending.PushBack( ProgramCounter + Instruction.Alternate );
                break;

            case RegexOpcode::Character:
                Valid     = Candidate == RegexNoValue || Candidate == Instruction.Argument;
                Candidate = Instruction.Argument;
                break;

            case RegexOpcode::CharacterFolded:
            case RegexOpcode::Any:
            case RegexOpcode::AnyExceptNewline:
            case RegexOpcode::Class:
            case RegexOpcode::Match:
                Valid = false;
                break;

            default:
                Valid = Pending.PushBack( ProgramCounter + 1 );
                break;
        }
    }

    if ( Valid )
    {
        Program.FirstUnit = Candidate;
    }
}

PCSTR
Std::GetRegexErrorName(
    _In_ RegexError Error
    ) noexcept
{
    switch ( Error )
    {
        case RegexError::None:
            return "None";
        case RegexError::NotCompiled:
            return "NotCompiled";
        case RegexError::OutOfMemory:
            return "OutOfMemory";
        case RegexError::MissingParenthesis:
            return "MissingParenthesis";
        case RegexError::UnmatchedParenthesis:
            return "UnmatchedParenthesis";
        case RegexError::MissingBracket:
            return "MissingBracket";
        case RegexError::InvalidEscape:
            return "InvalidEscape";
        case RegexError::InvalidRange:
            return "InvalidRange";
        case RegexError::NothingToRepeat:
            return "NothingToRepeat";
        case RegexError::RepeatTooLarge:
            return "RepeatTooLarge";
        case RegexError::TooComplex:
            return "TooComplex";
        case RegexError::Unsupported:
            return "Unsupported";
        default:
            return "Unknown";
    }
}

ULONG
Std::RegexMatch::GroupCount(
    VOID
    ) const noexcept
{
    return Groups;
}

bool
Std::RegexMatch::IsGroupMatched(
    _In_ ULONG Group
    ) const noexcept
{
    if ( Group >= Groups )
    {
        return false;
    }

    const SIZE_T Begin  = Slots[ static_cast< SIZE_T >( Group ) * 2 ];
    const SIZE_T Finish = Slots[ static_cast< SIZE_T >( Group ) * 2 + 1 ];

    return Begin != NotFound && Finish != NotFound && Finish >= Begin;
}

SIZE_T
Std::RegexMatch::Position(
    _In_ ULONG Group
    ) const noexcept
{
    return IsGroupMatched( Group ) ? Slots[ static_cast< SIZE_T >( Group ) * 2 ] : NotFound;
}

SIZE_T
Std::RegexMatch::Length(
    _In_ ULONG Group
    ) const noexcept
{
    if ( !IsGroupMatched( Group ) )
    {
        return 0;
    }

    return Slots[ static_cast< SIZE_T >( Group ) * 2 + 1 ] - Slots[ static_cast< SIZE_T >( Group ) * 2 ];
}

SIZE_T
Std::RegexMatch::End(
    _In_ ULONG Group
    ) const noexcept
{
    return IsGroupMatched( Group ) ? Slots[ static_cast< SIZE_T >( Group ) * 2 + 1 ] : NotFound;
}

bool
Std::RegexMatch::IsOutOfMemory(
    VOID
    ) const noexcept
{
    return OutOfMemory;
}

bool
Std::RegexMatch::Prepare(
    _In_ SIZE_T InstructionCount,
    _In_ SIZE_T ThreadLimit,
    _In_ SIZE_T SlotCount
    )
{
    const SIZE_T ThreadSlotCount = ThreadLimit * SlotCount * 2;
    const SIZE_T StackCount      = ( InstructionCount * 2 + 2 ) * 2;

    return ( Slots.Size() >= SlotCount || Slots.Resize( SlotCount ) ) &&
           ( ThreadSlots.Size() >= ThreadSlotCount || ThreadSlots.Resize( ThreadSlotCount ) ) &&
           ( ThreadProgramCounters.Size() >= ThreadLimit * 2 || ThreadProgramCounters.Resize( ThreadLimit * 2 ) ) &&
           ( Visited.Size() >= InstructionCount || Visited.Resize( InstructionCount ) ) &&
           ( Stack.Size() >= StackCount || Stack.Resize( StackCount ) ) &&
           ( Working.Size() >= SlotCount || Working.Resize( SlotCount ) );
}

template< typename CharacterType >
Std::RegexError
Std::BasicRegex< CharacterType >::Compile(
    _In_ ViewType Pattern,
    _In_ RegexOptions Options
    )
{
    Vector< ULONG >        CodePoints;
    Internal::RegexProgram Program;

    Compiled    = Internal::RegexProgram();
    ErrorOffset = 0;

    if ( !CodePoints.Reserve( Pattern.Size() ) )
    {
        Error = RegexError::OutOfMemory;
        return Error;
    }

    for ( SIZE_T Position = 0; Position < Pattern.Size(); )
    {
        SIZE_T Width = 0;

        if ( !CodePoints.PushBack( Internal::DecodeAt( Pattern.Data(), Pattern.Size(), Position, Width ) ) )
        {
            Error = RegexError::OutOfMemory;
            return Error;
        }

        Position += Width;
    }

    Internal::RegexBuilder Builder( CodePoints.Data(), CodePoints.Size(), Options, Program );

    const RegexError Status = Builder.Build();

    if ( Status != RegexError::None )
    {
        const SIZE_T ErrorCodePoint = Builder.GetErrorPosition();
        SIZE_T       Position       = 0;

        for ( SIZE_T CodePoint = 0; CodePoint < ErrorCodePoint && Position < Pattern.Size(); CodePoint++ )
        {
            SIZE_T Width = 0;

            static_cast< VOID >( Internal::DecodeAt( Pattern.Data(), Pattern.Size(), Position, Width ) );

            Position += Width;
        }

        Error       = Status;
        ErrorOffset = Position;

        return Status;
    }

    Compiled          = Std::Move( Program );
    Compiled.Identity = Internal::NextRegexIdentity();
    Error             = RegexError::None;
    LiteralComplete   = Compiled.LiteralOnly;

    Literal.Clear();

    for ( const ULONG CodePoint : Compiled.Prefix )
    {
        bool Stored = true;

        if constexpr ( sizeof( CharacterType ) == 1 )
        {
            if ( CodePoint > 0xFF )
            {
                LiteralComplete = false;
                break;
            }

            Stored = Literal.PushBack( static_cast< CharacterType >( CodePoint ) );
        }
        else
        {
            if ( CodePoint - 0xD800 < 0x800 )
            {
                LiteralComplete = false;
                break;
            }

            if ( CodePoint > 0xFFFF )
            {
                Stored =
                    Literal.PushBack( static_cast< CharacterType >( 0xD800 + ( ( CodePoint - 0x10000 ) >> 10 ) ) ) &&
                    Literal.PushBack( static_cast< CharacterType >( 0xDC00 + ( ( CodePoint - 0x10000 ) & 0x3FF ) ) );
            }
            else
            {
                Stored = Literal.PushBack( static_cast< CharacterType >( CodePoint ) );
            }
        }

        if ( !Stored )
        {
            Literal.Clear();
            LiteralComplete = false;
            break;
        }
    }

    return RegexError::None;
}

template< typename CharacterType >
ULONG
Std::BasicRegex< CharacterType >::ExecuteDfa(
    _In_ ViewType Text,
    _In_ SIZE_T Offset,
    _In_ bool StopAtFirstMatch,
    _Inout_ RegexMatch& Match,
    _Out_ SIZE_T& Restart
    ) const
{
    Restart = Offset;

    if constexpr ( sizeof( CharacterType ) != 1 )
    {
        UNREFERENCED_PARAMETER( Text );
        UNREFERENCED_PARAMETER( StopAtFirstMatch );
        UNREFERENCED_PARAMETER( Match );

        return 2;
    }
    else
    {
        Internal::RegexDfaCache& Cache   = Match.Dfa;
        const SIZE_T             Count   = Compiled.Instructions.Size();
        const SIZE_T             Classes = Compiled.ByteClassCount;

        if ( Cache.Identity != Compiled.Identity )
        {
            Cache.Identity   = 0;
            Cache.Generation = 0;
            Cache.Start      = Internal::RegexDfaUnknown;

            Cache.States.Clear();
            Cache.Lists.Clear();
            Cache.Transitions.Clear();
            Cache.Scratch.Clear();
            Cache.Table.Clear();
            Cache.Visited.Clear();

            if (
                !Cache.Table.Resize( 64 )        ||
                !Cache.Visited.Resize( Count )   ||
                !Cache.Stack.Resize( Count + 1 ) ||
                !Cache.Scratch.Reserve( Count )
               )
            {
                return 2;
            }

            Cache.Identity = Compiled.Identity;
        }

        auto Encode = [ & ]( _In_ ULONG Target ) -> ULONG
        {
            if ( Target == Internal::RegexDfaDead || Target == Internal::RegexDfaUnknown )
            {
                return Target;
            }

            const ULONG Row     = static_cast< ULONG >( Target * Classes );
            const UCHAR Flags   = Cache.States[ Target ].Flags;
            const bool  Special = ( Flags & ( Internal::RegexDfaMatch | Internal::RegexDfaFresh ) ) != 0;

            return Special ? ( Internal::RegexDfaSpecial | Row ) : Row;
        };

        if ( Cache.Start == Internal::RegexDfaUnknown )
        {
            Internal::NextDfaGeneration( Cache );
            Cache.Scratch.Clear();

            if ( !Internal::DfaClosure( Compiled, Cache, 0 ) )
            {
                return 2;
            }

            const ULONG Start =
                Internal::AddDfaState( Compiled, Cache, Internal::RegexDfaOpen | Internal::RegexDfaFresh );

            if (
                Start == Internal::RegexDfaUnknown ||
                Start == Internal::RegexDfaDead    ||
                !Cache.StartSelf.Resize( 256 )
               )
            {
                return 2;
            }

            UCHAR SelfClasses[ 256 ] = {};

            for ( SIZE_T Class = 0; Class < Classes; Class++ )
            {
                const ULONG Next = Internal::DfaStep( Compiled, Cache, Start, Compiled.ClassRepresentatives[ Class ] );

                if ( Next == Internal::RegexDfaUnknown )
                {
                    return 2;
                }

                Cache.Transitions[ Start * Classes + Class ] = Encode( Next );
                SelfClasses[ Class ]                         = Next == Start ? 1 : 0;
            }

            ULONG Leaving = 0;

            Cache.StartSet     = 0;
            Cache.StartSetSize = 0;

            for ( ULONG Value = 0; Value < 256; Value++ )
            {
                Cache.StartSelf[ Value ] = SelfClasses[ Compiled.ByteClasses[ Value ] ];

                if ( Cache.StartSelf[ Value ] == 0 )
                {
                    if ( Leaving < 3 )
                    {
                        Cache.StartSet |= Value << ( Leaving * 8 );
                    }

                    Leaving++;
                }
            }

            if ( Leaving != 0 && Leaving <= 3 )
            {
                for ( ULONG Slot = Leaving; Slot < 3; Slot++ )
                {
                    Cache.StartSet |= ( Cache.StartSet & 0xFF ) << ( Slot * 8 );
                }

                Cache.StartSetSize = Leaving;
            }

            Cache.Start = Start;
        }

        const UCHAR* Bytes     = reinterpret_cast< const UCHAR* >( Text.Data() );
        const UCHAR* Self      = Cache.StartSelf.Data();
        const SIZE_T Size      = Text.Size();
        const ULONG  FirstUnit = Compiled.FirstUnit;
        SIZE_T       Position  = Offset;
        ULONG        Row       = static_cast< ULONG >( Cache.Start * Classes );
        ULONG        Entered   = Internal::RegexDfaSpecial | Row;
        bool         Found     = false;

        for ( ;; )
        {
            if ( ( Entered & Internal::RegexDfaSpecial ) != 0 )
            {
                const UCHAR Flags = Cache.States[ Row / Classes ].Flags;

                if ( ( Flags & Internal::RegexDfaMatch ) != 0 )
                {
                    Found = true;

                    if ( StopAtFirstMatch )
                    {
                        return 1;
                    }
                }

                if ( ( Flags & Internal::RegexDfaFresh ) != 0 && Position < Size )
                {
                    if ( Literal.Size() >= 2 )
                    {
                        const SIZE_T Skip = FindLiteral( Text, Position );

                        Position = Skip == Crt::SubstringNotFound ? Size : Position + Skip;
                    }
                    else if ( FirstUnit <= 0xFF )
                    {
                        Position +=
                            Crt::FindByte( Bytes + Position, static_cast< UCHAR >( FirstUnit ), Size - Position );
                    }
                    else if ( Cache.StartSetSize != 0 )
                    {
                        Position += CrtFindAnyByte( Bytes + Position, Cache.StartSet, Size - Position );
                    }
                    else
                    {
                        while ( Position < Size && Self[ Bytes[ Position ] ] != 0 )
                        {
                            Position++;
                        }
                    }

                    Restart = Position;

                    if ( Position >= Size )
                    {
                        break;
                    }
                }
            }

            const ULONG* Transitions = Cache.Transitions.Data();
            ULONG        Value       = 0;

            while ( Position < Size )
            {
                Value = Transitions[ Row + Compiled.ByteClasses[ Bytes[ Position ] ] ];

                if ( ( Value & Internal::RegexDfaSpecial ) != 0 )
                {
                    break;
                }

                Row = Value;
                Position++;
            }

            if ( Position >= Size )
            {
                break;
            }

            const UCHAR  Class = Compiled.ByteClasses[ Bytes[ Position ] ];
            const SIZE_T Index = static_cast< SIZE_T >( Row ) + Class;

            if ( Value == Internal::RegexDfaUnknown )
            {
                const ULONG Next = Internal::DfaStep(
                    Compiled,
                    Cache,
                    Row / static_cast< ULONG >( Classes ),
                    Compiled.ClassRepresentatives[ Class ]
                );

                if ( Next == Internal::RegexDfaUnknown )
                {
                    return 2;
                }

                Value                      = Encode( Next );
                Cache.Transitions[ Index ] = Value;
            }

            if ( Value == Internal::RegexDfaDead )
            {
                break;
            }

            Row     = Value & ~Internal::RegexDfaSpecial;
            Entered = Value;
            Position++;
        }

        return Found ? 1 : 0;
    }
}

template< typename CharacterType >
SIZE_T
Std::BasicRegex< CharacterType >::FindLiteral(
    _In_ ViewType Text,
    _In_ SIZE_T Offset
    ) const noexcept
{
    if constexpr ( sizeof( CharacterType ) == 1 )
    {
        return Crt::FindNarrowSubstring( Text.Data() + Offset, Text.Size() - Offset, Literal.Data(), Literal.Size() );
    }
    else
    {
        return Crt::FindWideSubstring( Text.Data() + Offset, Text.Size() - Offset, Literal.Data(), Literal.Size() );
    }
}

template< typename CharacterType >
bool
Std::BasicRegex< CharacterType >::Execute(
    _In_ ViewType Text,
    _In_ SIZE_T Offset,
    _In_ Internal::RegexMode Mode,
    _Inout_ RegexMatch& Match
    ) const
{
    Match.OutOfMemory = false;
    Match.Groups      = 0;

    if ( !IsCompiled() || Offset > Text.Size() )
    {
        return false;
    }

    const bool   Captures  = Mode == Internal::RegexMode::Search || Mode == Internal::RegexMode::FullMatch;
    const bool   Full      = Mode == Internal::RegexMode::FullMatch || Mode == Internal::RegexMode::FullMatchExists;
    const SIZE_T SlotCount = Captures ? static_cast< SIZE_T >( Compiled.CaptureCount ) * 2 : 0;
    const SIZE_T InstructionCount = Compiled.Instructions.Size();
    const SIZE_T ThreadLimit      = Compiled.ThreadLimit;

    if ( !Match.Prepare( InstructionCount, ThreadLimit, SlotCount ) )
    {
        Match.OutOfMemory = true;
        return false;
    }

    if ( LiteralComplete )
    {
        SIZE_T Found = Crt::SubstringNotFound;

        if ( Full )
        {
            Found = Text.Size() == Literal.Size() && FindLiteral( Text, 0 ) == 0 ? 0 : Crt::SubstringNotFound;
        }
        else
        {
            Found = FindLiteral( Text, Offset );
            Found = Found != Crt::SubstringNotFound ? Offset + Found : Found;
        }

        if ( Found == Crt::SubstringNotFound )
        {
            return false;
        }

        if ( Captures )
        {
            Match.Slots[ 0 ] = Found;
            Match.Slots[ 1 ] = Found + Literal.Size();
            Match.Groups     = 1;
        }

        return true;
    }

    if ( Compiled.DfaEligible && !Full )
    {
        SIZE_T      Restart = Offset;
        const ULONG Result  = ExecuteDfa( Text, Offset, !Captures, Match, Restart );

        if ( Result == 0 )
        {
            return false;
        }

        if ( Result == 1 )
        {
            if ( !Captures )
            {
                return true;
            }

            Offset = Restart;
        }
    }

    const CharacterType* Characters  = Text.Data();
    const SIZE_T         Size        = Text.Size();
    const ULONG          UnitLimit   = sizeof( CharacterType ) == 1 ? 0xFF : 0xFFFF;
    const ULONG          FirstUnit   = Compiled.FirstUnit;
    const bool           CanSkip     = FirstUnit <= UnitLimit && ( FirstUnit < 0xD800 || FirstUnit > 0xDFFF );
    const bool           Restartable = !Full && !Compiled.AnchoredStart;
    SIZE_T*              Visited     = Match.Visited.Data();
    SIZE_T*              Working     = Match.Working.Data();
    SIZE_T*              Stack       = Match.Stack.Data();
    SIZE_T*              Best        = Match.Slots.Data();

    Internal::RegexThreadList Current = { 0, Match.ThreadProgramCounters.Data(), Match.ThreadSlots.Data() };
    Internal::RegexThreadList Next    = {
        0,
        Match.ThreadProgramCounters.Data() + ThreadLimit,
        Match.ThreadSlots.Data() + ThreadLimit * SlotCount,
    };

    for ( SIZE_T Index = 0; Index < InstructionCount; Index++ )
    {
        Visited[ Index ] = 0;
    }

    SIZE_T Generation = 1;
    SIZE_T Position   = Offset;
    bool   Matched    = false;

    for ( ;; )
    {
        SIZE_T Width     = 0;
        ULONG  CodePoint = Internal::RegexNoValue;

        if ( !Matched && Current.Count == 0 )
        {
            if ( Position != Offset && !Restartable )
            {
                break;
            }

            if ( Literal.Size() >= 2 )
            {
                const SIZE_T Skip = FindLiteral( Text, Position );

                if ( Skip == Crt::SubstringNotFound || ( Skip != 0 && !Restartable ) )
                {
                    break;
                }

                if ( Skip != 0 )
                {
                    Position += Skip;
                    Generation++;
                }
            }
            else if ( CanSkip )
            {
                if ( Position >= Size )
                {
                    break;
                }

                const SIZE_T Skip = Internal::FindUnit( Characters + Position, FirstUnit, Size - Position );

                if ( Skip == Size - Position || ( Skip != 0 && !Restartable ) )
                {
                    break;
                }

                if ( Skip != 0 )
                {
                    Position += Skip;
                    Generation++;
                }
            }
        }

        if ( Position < Size )
        {
            CodePoint = Internal::DecodeAt( Characters, Size, Position, Width );
        }

        if ( !Matched && ( Position == Offset || Restartable ) )
        {
            for ( SIZE_T Slot = 0; Slot < SlotCount; Slot++ )
            {
                Working[ Slot ] = RegexMatch::NotFound;
            }

            Internal::AddThread(
                Compiled,
                Current,
                0,
                Working,
                SlotCount,
                Visited,
                Generation,
                Stack,
                Position,
                Size,
                Internal::UnitAt( Characters, Size, Position - 1 ),
                Internal::UnitAt( Characters, Size, Position )
            );
        }

        if ( Current.Count == 0 )
        {
            if ( Matched || !Restartable || Position >= Size )
            {
                break;
            }

            Position += Width;
            Generation++;
            continue;
        }

        const SIZE_T NextGeneration = Generation + 1;
        const SIZE_T NextPosition   = Position + Width;

        Next.Count = 0;

        for ( ULONG Thread = 0; Thread < Current.Count; Thread++ )
        {
            const ULONG                       ProgramCounter = Current.ProgramCounters[ Thread ];
            const Internal::RegexInstruction& Instruction    = Compiled.Instructions[ ProgramCounter ];
            const SIZE_T*                     Slots = Current.Slots + static_cast< SIZE_T >( Thread ) * SlotCount;

            if ( Instruction.Opcode == Internal::RegexOpcode::Match )
            {
                if ( Full && Position != Size )
                {
                    continue;
                }

                Matched = true;

                if ( !Captures )
                {
                    return true;
                }

                for ( SIZE_T Slot = 0; Slot < SlotCount; Slot++ )
                {
                    Best[ Slot ] = Slots[ Slot ];
                }

                break;
            }

            if ( Position < Size && Internal::Consumes( Compiled, Instruction, CodePoint ) )
            {
                for ( SIZE_T Slot = 0; Slot < SlotCount; Slot++ )
                {
                    Working[ Slot ] = Slots[ Slot ];
                }

                Internal::AddThread(
                    Compiled,
                    Next,
                    ProgramCounter + 1,
                    Working,
                    SlotCount,
                    Visited,
                    NextGeneration,
                    Stack,
                    NextPosition,
                    Size,
                    Internal::UnitAt( Characters, Size, NextPosition - 1 ),
                    Internal::UnitAt( Characters, Size, NextPosition )
                );
            }
        }

        const Internal::RegexThreadList Swap = Current;

        Current    = Next;
        Next       = Swap;
        Generation = NextGeneration;

        if ( Position >= Size )
        {
            break;
        }

        Position = NextPosition;
    }

    if ( Matched )
    {
        Match.Groups = Compiled.CaptureCount;
    }

    return Matched;
}

template< typename CharacterType >
bool
Std::BasicRegex< CharacterType >::IsMatch(
    _In_ ViewType Text
    ) const
{
    RegexMatch Match;

    return Execute( Text, 0, Internal::RegexMode::SearchExists, Match );
}

template< typename CharacterType >
bool
Std::BasicRegex< CharacterType >::IsFullMatch(
    _In_ ViewType Text
    ) const
{
    RegexMatch Match;

    return Execute( Text, 0, Internal::RegexMode::FullMatchExists, Match );
}

template< typename CharacterType >
bool
Std::BasicRegex< CharacterType >::Search(
    _In_ ViewType Text,
    _Inout_ RegexMatch& Match,
    _In_ SIZE_T Offset
    ) const
{
    return Execute( Text, Offset, Internal::RegexMode::Search, Match );
}

template< typename CharacterType >
bool
Std::BasicRegex< CharacterType >::FullMatch(
    _In_ ViewType Text,
    _Inout_ RegexMatch& Match
    ) const
{
    return Execute( Text, 0, Internal::RegexMode::FullMatch, Match );
}

template< typename CharacterType >
SIZE_T
Std::BasicRegex< CharacterType >::NextSearchOffset(
    _In_ ViewType Text,
    _In_ const RegexMatch& Match
    ) noexcept
{
    const SIZE_T End = Match.End( 0 );

    if ( End == RegexMatch::NotFound || End >= Text.Size() )
    {
        return Text.Size() + 1;
    }

    if ( Match.Length( 0 ) != 0 )
    {
        return End;
    }

    SIZE_T Width = 0;

    static_cast< VOID >( Internal::DecodeAt( Text.Data(), Text.Size(), End, Width ) );

    return End + Width;
}

template< typename CharacterType >
bool
Std::BasicRegex< CharacterType >::AppendReplacement(
    _In_ ViewType Text,
    _In_ ViewType Replacement,
    _In_ const RegexMatch& Match,
    _Inout_ StringType& Output
    ) const
{
    SIZE_T Index = 0;

    while ( Index < Replacement.Size() )
    {
        const CharacterType Current = Replacement[ Index ];
        ULONG               Group   = Internal::RegexNoValue;
        SIZE_T              Skip    = 1;

        if ( Current == CharacterType( '$' ) && Index + 1 < Replacement.Size() )
        {
            const ULONG Next = Internal::UnitAt( Replacement.Data(), Replacement.Size(), Index + 1 );

            if ( Next == '$' )
            {
                Skip = 2;
            }
            else if ( Next == '&' )
            {
                Group = 0;
                Skip  = 2;
            }
            else if ( Internal::IsDecimalDigit( Next ) )
            {
                Group = Next - '0';
                Skip  = 2;
            }
            else if ( Next == '{' )
            {
                SIZE_T Cursor = Index + 2;
                ULONG  Value  = 0;

                while (
                    Cursor < Replacement.Size()                                                                    &&
                    Cursor - Index < 7                                                                             &&
                    Internal::IsDecimalDigit( Internal::UnitAt( Replacement.Data(), Replacement.Size(), Cursor ) )
                      )
                {
                    Value = Value * 10 + ( Internal::UnitAt( Replacement.Data(), Replacement.Size(), Cursor ) - '0' );
                    Cursor++;
                }

                if (
                    Cursor > Index + 2                            &&
                    Cursor < Replacement.Size()                   &&
                    Replacement[ Cursor ] == CharacterType( '}' )
                   )
                {
                    Group = Value;
                    Skip  = Cursor + 1 - Index;
                }
            }
        }

        if ( Group != Internal::RegexNoValue && Group > GetGroupCount() )
        {
            Group = Internal::RegexNoValue;
            Skip  = 1;
        }

        bool Appended = true;

        if ( Group != Internal::RegexNoValue )
        {
            if ( Match.IsGroupMatched( Group ) )
            {
                Appended = Output.Append( ViewType( Text.Data() + Match.Position( Group ), Match.Length( Group ) ) );
            }
        }
        else if ( Skip == 2 )
        {
            Appended = Output.Append( CharacterType( '$' ) );
        }
        else
        {
            Appended = Output.Append( Current );
        }

        if ( !Appended )
        {
            return false;
        }

        Index += Skip;
    }

    return true;
}

template< typename CharacterType >
bool
Std::BasicRegex< CharacterType >::Replace(
    _In_ ViewType Text,
    _In_ ViewType Replacement,
    _Inout_ StringType& Output
    ) const
{
    if ( !IsCompiled() )
    {
        return false;
    }

    StringType Result;
    RegexMatch Match;
    SIZE_T     Offset = 0;
    SIZE_T     Copied = 0;

    while ( Offset <= Text.Size() && Search( Text, Match, Offset ) )
    {
        if (
            !Result.Append( ViewType( Text.Data() + Copied, Match.Position() - Copied ) ) ||
            !AppendReplacement( Text, Replacement, Match, Result )
           )
        {
            return false;
        }

        Copied = Match.End();
        Offset = NextSearchOffset( Text, Match );
    }

    if ( Match.IsOutOfMemory() || !Result.Append( ViewType( Text.Data() + Copied, Text.Size() - Copied ) ) )
    {
        return false;
    }

    Output = Std::Move( Result );

    return true;
}

template class Std::BasicRegex< CHAR >;
template class Std::BasicRegex< WCHAR >;
