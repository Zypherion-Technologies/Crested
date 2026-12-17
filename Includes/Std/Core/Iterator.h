#pragma once

#include "Std/Core/Concepts.h"
#include "Std/Core/Utility.h"

namespace Std
{
    template< typename Iterator >
    using IteratorValue = RemoveConstVolatileReference< decltype( *DeclareValue< Iterator& >() ) >;

    template< typename Iterator >
    [[nodiscard]]
    constexpr SSIZE_T
    Distance(
        _In_ Iterator First,
        _In_ Iterator Last
        )
    {
        if constexpr ( RandomAccessIterator< Iterator > )
        {
            return static_cast< SSIZE_T >( Last - First );
        }
        else
        {
            SSIZE_T Count = 0;

            while ( First != Last )
            {
                ++First;
                ++Count;
            }

            return Count;
        }
    }

    template< typename Iterator >
    constexpr VOID
    Advance(
        _Inout_ Iterator& Position,
        _In_ SSIZE_T Offset
        )
    {
        if constexpr ( RandomAccessIterator< Iterator > )
        {
            Position = Position + Offset;
        }
        else
        {
            for ( ; Offset > 0; Offset-- )
            {
                ++Position;
            }

            for ( ; Offset < 0; Offset++ )
            {
                --Position;
            }
        }
    }

    template< typename Iterator >
    [[nodiscard]]
    constexpr Iterator
    Next(
        _In_ Iterator Position,
        _In_ SSIZE_T Offset = 1
        )
    {
        Advance( Position, Offset );

        return Position;
    }

    template< typename Iterator >
    [[nodiscard]]
    constexpr Iterator
    Previous(
        _In_ Iterator Position,
        _In_ SSIZE_T Offset = 1
        )
    {
        Advance( Position, -Offset );

        return Position;
    }

    template< typename Container >
    [[nodiscard]]
    constexpr auto
    Begin(
        _In_ Container& Value
        ) -> decltype( Value.begin() )
    {
        return Value.begin();
    }

    template< typename Container >
    [[nodiscard]]
    constexpr auto
    End(
        _In_ Container& Value
        ) -> decltype( Value.end() )
    {
        return Value.end();
    }

    template< typename Type, SIZE_T Count >
    [[nodiscard]]
    constexpr Type*
    Begin(
        _In_ Type ( &Array )[ Count ]
        ) noexcept
    {
        return Array;
    }

    template< typename Type, SIZE_T Count >
    [[nodiscard]]
    constexpr Type*
    End(
        _In_ Type ( &Array )[ Count ]
        ) noexcept
    {
        return Array + Count;
    }

    template< typename Type, SIZE_T Count >
    [[nodiscard]]
    constexpr SIZE_T
    Size(
        _In_ const Type ( &Array )[ Count ]
        ) noexcept
    {
        UNREFERENCED_PARAMETER( Array );

        return Count;
    }

    template< typename Iterator >
    class ReverseIterator
    {
    public:
        constexpr ReverseIterator(
            VOID
            ) :
            Current()
        {
        }

        constexpr explicit ReverseIterator(
            _In_ Iterator Position
            ) :
            Current( Position )
        {
        }

        [[nodiscard]]
        constexpr Iterator
        Base(
            VOID
            ) const
        {
            return Current;
        }

        [[nodiscard]]
        constexpr decltype( auto )
        operator*(
            VOID
            ) const
        {
            Iterator Previous = Current;

            --Previous;

            return *Previous;
        }

        [[nodiscard]]
        constexpr decltype( auto )
        operator[](
            _In_ SSIZE_T Offset
            ) const
        {
            return *( *this + Offset );
        }

        constexpr ReverseIterator&
        operator++(
            VOID
            )
        {
            --Current;

            return *this;
        }

        constexpr ReverseIterator
        operator++(
            _In_ INT
            )
        {
            ReverseIterator Previous = *this;

            --Current;

            return Previous;
        }

        constexpr ReverseIterator&
        operator--(
            VOID
            )
        {
            ++Current;

            return *this;
        }

        constexpr ReverseIterator
        operator--(
            _In_ INT
            )
        {
            ReverseIterator Previous = *this;

            ++Current;

            return Previous;
        }

        constexpr ReverseIterator&
        operator+=(
            _In_ SSIZE_T Offset
            )
        {
            Advance( Current, -Offset );

            return *this;
        }

        constexpr ReverseIterator&
        operator-=(
            _In_ SSIZE_T Offset
            )
        {
            Advance( Current, Offset );

            return *this;
        }

        [[nodiscard]]
        constexpr ReverseIterator
        operator+(
            _In_ SSIZE_T Offset
            ) const
        {
            return ReverseIterator( Std::Previous( Current, Offset ) );
        }

        [[nodiscard]]
        constexpr ReverseIterator
        operator-(
            _In_ SSIZE_T Offset
            ) const
        {
            return ReverseIterator( Std::Next( Current, Offset ) );
        }

        [[nodiscard]]
        constexpr SSIZE_T
        operator-(
            _In_ const ReverseIterator& Other
            ) const
        {
            return static_cast< SSIZE_T >( Other.Current - Current );
        }

        [[nodiscard]]
        constexpr bool
        operator==(
            _In_ const ReverseIterator& Other
            ) const
        {
            return Current == Other.Current;
        }

        [[nodiscard]]
        constexpr bool
        operator<(
            _In_ const ReverseIterator& Other
            ) const
        {
            return Other.Current < Current;
        }

    private:
        Iterator Current;
    };

    template< typename Iterator >
    [[nodiscard]]
    constexpr ReverseIterator< Iterator >
    MakeReverseIterator(
        _In_ Iterator Position
        )
    {
        return ReverseIterator< Iterator >( Position );
    }
}
