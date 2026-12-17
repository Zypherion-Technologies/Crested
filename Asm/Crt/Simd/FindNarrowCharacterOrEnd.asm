INCLUDE Simd.inc

            .code

IFDEF RAX

USE_SSE2
SCAN_TERMINATOR     CrtFindNarrowCharacterOrEndSse2, 1, 1

IFNDEF CRT_KERNEL_MODE
USE_AVX2
SCAN_TERMINATOR     CrtFindNarrowCharacterOrEndAvx2, 1, 1
ENDIF

DISPATCH            CrtFindNarrowCharacterOrEnd, CrtFindNarrowCharacterOrEndSse2, CrtFindNarrowCharacterOrEndAvx2

ELSE

USE_SSE2
SCAN_TERMINATOR     _CrtFindNarrowCharacterOrEndSse2, 1, 1

USE_AVX2
SCAN_TERMINATOR     _CrtFindNarrowCharacterOrEndAvx2, 1, 1

DISPATCH            _CrtFindNarrowCharacterOrEnd, _CrtFindNarrowCharacterOrEndSse2, _CrtFindNarrowCharacterOrEndAvx2

ENDIF

            END
