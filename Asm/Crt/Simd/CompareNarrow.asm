INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
COMPARE_STRINGS     CrtCompareNarrowSse2, 1

IFNDEF CRT_KERNEL_MODE
USE_AVX2
COMPARE_STRINGS     CrtCompareNarrowAvx2, 1
ENDIF

DISPATCH            CrtCompareNarrow, CrtCompareNarrowSse2, CrtCompareNarrowAvx2

ELSE

USE_SSE2
COMPARE_STRINGS     _CrtCompareNarrowSse2, 1

USE_AVX2
COMPARE_STRINGS     _CrtCompareNarrowAvx2, 1

DISPATCH            _CrtCompareNarrow, _CrtCompareNarrowSse2, _CrtCompareNarrowAvx2

ENDIF

            END
