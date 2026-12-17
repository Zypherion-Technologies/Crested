INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
FIND_PAIR           CrtFindWidePairSse2, 2

IFNDEF CRT_KERNEL_MODE
USE_AVX2
FIND_PAIR           CrtFindWidePairAvx2, 2
ENDIF

DISPATCH            CrtFindWidePair, CrtFindWidePairSse2, CrtFindWidePairAvx2

ELSE

USE_SSE2
FIND_PAIR           _CrtFindWidePairSse2, 2

USE_AVX2
FIND_PAIR           _CrtFindWidePairAvx2, 2

DISPATCH            _CrtFindWidePair, _CrtFindWidePairSse2, _CrtFindWidePairAvx2

ENDIF

            END
