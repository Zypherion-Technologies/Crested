INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
FILL_BYTES          CrtFillBytesSse2

IFNDEF CRT_KERNEL_MODE
USE_AVX2
FILL_BYTES          CrtFillBytesAvx2
ENDIF

DISPATCH            CrtFillBytes, CrtFillBytesSse2, CrtFillBytesAvx2

ELSE

USE_SSE2
FILL_BYTES          _CrtFillBytesSse2

USE_AVX2
FILL_BYTES          _CrtFillBytesAvx2

DISPATCH            _CrtFillBytes, _CrtFillBytesSse2, _CrtFillBytesAvx2

ENDIF

            END
