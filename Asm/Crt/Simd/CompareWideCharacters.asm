INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
COMPARE_WIDE        CrtCompareWideCharactersSse2

IFNDEF CRT_KERNEL_MODE
USE_AVX2
COMPARE_WIDE        CrtCompareWideCharactersAvx2
ENDIF

DISPATCH            CrtCompareWideCharacters, CrtCompareWideCharactersSse2, CrtCompareWideCharactersAvx2

ELSE

USE_SSE2
COMPARE_WIDE        _CrtCompareWideCharactersSse2

USE_AVX2
COMPARE_WIDE        _CrtCompareWideCharactersAvx2

DISPATCH            _CrtCompareWideCharacters, _CrtCompareWideCharactersSse2, _CrtCompareWideCharactersAvx2

ENDIF

            END
