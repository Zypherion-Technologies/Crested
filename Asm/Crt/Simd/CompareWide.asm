INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
COMPARE_STRINGS     CrtCompareWideSse2, 2

IFNDEF CRT_KERNEL_MODE
USE_AVX2
COMPARE_STRINGS     CrtCompareWideAvx2, 2
ENDIF

DISPATCH            CrtCompareWide, CrtCompareWideSse2, CrtCompareWideAvx2

ELSE

USE_SSE2
COMPARE_STRINGS     _CrtCompareWideSse2, 2

USE_AVX2
COMPARE_STRINGS     _CrtCompareWideAvx2, 2

DISPATCH            _CrtCompareWide, _CrtCompareWideSse2, _CrtCompareWideAvx2

ENDIF

            END
