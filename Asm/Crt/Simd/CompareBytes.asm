INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
COMPARE_BYTES       CrtCompareBytesSse2

IFNDEF CRT_KERNEL_MODE
USE_AVX2
COMPARE_BYTES       CrtCompareBytesAvx2
ENDIF

DISPATCH            CrtCompareBytes, CrtCompareBytesSse2, CrtCompareBytesAvx2

ELSE

USE_SSE2
COMPARE_BYTES       _CrtCompareBytesSse2

USE_AVX2
COMPARE_BYTES       _CrtCompareBytesAvx2

DISPATCH            _CrtCompareBytes, _CrtCompareBytesSse2, _CrtCompareBytesAvx2

ENDIF

            END
