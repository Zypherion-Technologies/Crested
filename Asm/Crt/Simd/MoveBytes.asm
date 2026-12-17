INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
MOVE_BYTES          CrtMoveBytesSse2

IFNDEF CRT_KERNEL_MODE
USE_AVX2
MOVE_BYTES          CrtMoveBytesAvx2
ENDIF

DISPATCH            CrtMoveBytes, CrtMoveBytesSse2, CrtMoveBytesAvx2

ELSE

USE_SSE2
MOVE_BYTES          _CrtMoveBytesSse2

USE_AVX2
MOVE_BYTES          _CrtMoveBytesAvx2

DISPATCH            _CrtMoveBytes, _CrtMoveBytesSse2, _CrtMoveBytesAvx2

ENDIF

            END
