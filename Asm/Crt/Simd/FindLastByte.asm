INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
FIND_LAST           CrtFindLastByteSse2, 1

IFNDEF CRT_KERNEL_MODE
USE_AVX2
FIND_LAST           CrtFindLastByteAvx2, 1
ENDIF

DISPATCH            CrtFindLastByte, CrtFindLastByteSse2, CrtFindLastByteAvx2

ELSE

USE_SSE2
FIND_LAST           _CrtFindLastByteSse2, 1

USE_AVX2
FIND_LAST           _CrtFindLastByteAvx2, 1

DISPATCH            _CrtFindLastByte, _CrtFindLastByteSse2, _CrtFindLastByteAvx2

ENDIF

            END
