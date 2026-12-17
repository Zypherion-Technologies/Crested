INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
FIND_INDEX          CrtFindWideSse2, 2

IFNDEF CRT_KERNEL_MODE
USE_AVX2
FIND_INDEX          CrtFindWideAvx2, 2
ENDIF

DISPATCH            CrtFindWide, CrtFindWideSse2, CrtFindWideAvx2

ELSE

USE_SSE2
FIND_INDEX          _CrtFindWideSse2, 2

USE_AVX2
FIND_INDEX          _CrtFindWideAvx2, 2

DISPATCH            _CrtFindWide, _CrtFindWideSse2, _CrtFindWideAvx2

ENDIF

            END
