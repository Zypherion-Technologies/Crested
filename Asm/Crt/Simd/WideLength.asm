INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
SCAN_TERMINATOR     CrtWideLengthSse2, 2, 0

IFNDEF CRT_KERNEL_MODE
USE_AVX2
SCAN_TERMINATOR     CrtWideLengthAvx2, 2, 0
ENDIF

DISPATCH            CrtWideLength, CrtWideLengthSse2, CrtWideLengthAvx2

ELSE

USE_SSE2
SCAN_TERMINATOR     _CrtWideLengthSse2, 2, 0

USE_AVX2
SCAN_TERMINATOR     _CrtWideLengthAvx2, 2, 0

DISPATCH            _CrtWideLength, _CrtWideLengthSse2, _CrtWideLengthAvx2

ENDIF

            END
