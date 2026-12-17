INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
SCAN_TERMINATOR     CrtNarrowLengthSse2, 1, 0

IFNDEF CRT_KERNEL_MODE
USE_AVX2
SCAN_TERMINATOR     CrtNarrowLengthAvx2, 1, 0
ENDIF

DISPATCH            CrtNarrowLength, CrtNarrowLengthSse2, CrtNarrowLengthAvx2

ELSE

USE_SSE2
SCAN_TERMINATOR     _CrtNarrowLengthSse2, 1, 0

USE_AVX2
SCAN_TERMINATOR     _CrtNarrowLengthAvx2, 1, 0

DISPATCH            _CrtNarrowLength, _CrtNarrowLengthSse2, _CrtNarrowLengthAvx2

ENDIF

            END
