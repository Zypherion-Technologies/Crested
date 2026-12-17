INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
FIND_INDEX          CrtFindByteSse2, 1

IFNDEF CRT_KERNEL_MODE
USE_AVX2
FIND_INDEX          CrtFindByteAvx2, 1
ENDIF

DISPATCH            CrtFindByte, CrtFindByteSse2, CrtFindByteAvx2

ELSE

USE_SSE2
FIND_INDEX          _CrtFindByteSse2, 1

USE_AVX2
FIND_INDEX          _CrtFindByteAvx2, 1

DISPATCH            _CrtFindByte, _CrtFindByteSse2, _CrtFindByteAvx2

ENDIF

            END
