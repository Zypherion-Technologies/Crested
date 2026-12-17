INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
FIND_LAST           CrtFindLastWideSse2, 2

IFNDEF CRT_KERNEL_MODE
USE_AVX2
FIND_LAST           CrtFindLastWideAvx2, 2
ENDIF

DISPATCH            CrtFindLastWide, CrtFindLastWideSse2, CrtFindLastWideAvx2

ELSE

USE_SSE2
FIND_LAST           _CrtFindLastWideSse2, 2

USE_AVX2
FIND_LAST           _CrtFindLastWideAvx2, 2

DISPATCH            _CrtFindLastWide, _CrtFindLastWideSse2, _CrtFindLastWideAvx2

ENDIF

            END
