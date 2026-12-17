INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
FIND_ANY            CrtFindAnyByteSse2

IFNDEF CRT_KERNEL_MODE
USE_AVX2
FIND_ANY            CrtFindAnyByteAvx2
ENDIF

DISPATCH            CrtFindAnyByte, CrtFindAnyByteSse2, CrtFindAnyByteAvx2

ELSE

USE_SSE2
FIND_ANY            _CrtFindAnyByteSse2

USE_AVX2
FIND_ANY            _CrtFindAnyByteAvx2

DISPATCH            _CrtFindAnyByte, _CrtFindAnyByteSse2, _CrtFindAnyByteAvx2

ENDIF

            END
