INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
SCAN_TERMINATOR     CrtFindWideCharacterOrEndSse2, 2, 1

IFNDEF CRT_KERNEL_MODE
USE_AVX2
SCAN_TERMINATOR     CrtFindWideCharacterOrEndAvx2, 2, 1
ENDIF

DISPATCH            CrtFindWideCharacterOrEnd, CrtFindWideCharacterOrEndSse2, CrtFindWideCharacterOrEndAvx2

ELSE

USE_SSE2
SCAN_TERMINATOR     _CrtFindWideCharacterOrEndSse2, 2, 1

USE_AVX2
SCAN_TERMINATOR     _CrtFindWideCharacterOrEndAvx2, 2, 1

DISPATCH            _CrtFindWideCharacterOrEnd, _CrtFindWideCharacterOrEndSse2, _CrtFindWideCharacterOrEndAvx2

ENDIF

            END
