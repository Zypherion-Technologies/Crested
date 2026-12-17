INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
FIND_PAIR           CrtFindBytePairSse2, 1

IFNDEF CRT_KERNEL_MODE
USE_AVX2
FIND_PAIR           CrtFindBytePairAvx2, 1
ENDIF

DISPATCH            CrtFindBytePair, CrtFindBytePairSse2, CrtFindBytePairAvx2

ELSE

USE_SSE2
FIND_PAIR           _CrtFindBytePairSse2, 1

USE_AVX2
FIND_PAIR           _CrtFindBytePairAvx2, 1

DISPATCH            _CrtFindBytePair, _CrtFindBytePairSse2, _CrtFindBytePairAvx2

ENDIF

            END
