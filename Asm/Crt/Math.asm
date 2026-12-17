IFDEF RAX

            EXTERN  CrtSimdLevel:DWORD

ELSE

            .686P
            .XMM
            .model flat

            EXTERN  _CrtSimdLevel:DWORD

CrtSimdLevel TEXTEQU <_CrtSimdLevel>

ENDIF

            .code

LOAD_CONSTANTS MACRO
            mov     eax, 43300000h
            movd    xmm3, eax
            psllq   xmm3, 32
            pcmpeqd xmm4, xmm4
            psrlq   xmm4, 1
            mov     eax, 3FF00000h
            movd    xmm5, eax
            psllq   xmm5, 32
ENDM

NEAREST_MAGNITUDE MACRO
            movapd  xmm1, xmm0
            andpd   xmm1, xmm4
            addsd   xmm1, xmm3
            subsd   xmm1, xmm3
ENDM

APPLY_SIGN MACRO
            movapd  xmm2, xmm4
            andnpd  xmm2, xmm0
            orpd    xmm1, xmm2
ENDM

LARGE_CHECK MACRO Target
            LOAD_CONSTANTS
            movapd  xmm1, xmm0
            andpd   xmm1, xmm4
            ucomisd xmm1, xmm3
            jae     Target
ENDM

FLOOR_BODY MACRO
            NEAREST_MAGNITUDE
            APPLY_SIGN
            movapd  xmm2, xmm0
            cmpltsd xmm2, xmm1
            andpd   xmm2, xmm5
            subsd   xmm1, xmm2
            movapd  xmm0, xmm1
ENDM

CEIL_BODY MACRO
            NEAREST_MAGNITUDE
            APPLY_SIGN
            movapd  xmm2, xmm1
            cmpltsd xmm2, xmm0
            andpd   xmm2, xmm5
            addsd   xmm1, xmm2
            APPLY_SIGN
            movapd  xmm0, xmm1
ENDM

TRUNC_BODY MACRO
            NEAREST_MAGNITUDE
            movapd  xmm2, xmm0
            andpd   xmm2, xmm4
            cmpltsd xmm2, xmm1
            andpd   xmm2, xmm5
            subsd   xmm1, xmm2
            APPLY_SIGN
            movapd  xmm0, xmm1
ENDM

RINT_BODY MACRO
            NEAREST_MAGNITUDE
            APPLY_SIGN
            movapd  xmm0, xmm1
ENDM

IFDEF RAX

ALIGN 16
CrtSquareRoot PROC
            sqrtsd  xmm0, xmm0
            ret
CrtSquareRoot ENDP

ALIGN 16
CrtSquareRootFloat PROC
            sqrtss  xmm0, xmm0
            ret
CrtSquareRootFloat ENDP

ROUNDING MACRO Name, Mode, Body
            LOCAL   Portable, Done
ALIGN 16
Name PROC
            cmp     DWORD PTR [CrtSimdLevel], 2
            jb      Portable
            roundsd xmm0, xmm0, Mode
            ret
Portable:
            LARGE_CHECK Done
            Body
Done:
            ret
Name ENDP
ENDM

ELSE

ALIGN 16
_CrtSquareRoot PROC
            movsd   xmm0, QWORD PTR [esp + 4]
            sqrtsd  xmm0, xmm0
            movsd   QWORD PTR [esp + 4], xmm0
            fld     QWORD PTR [esp + 4]
            ret
_CrtSquareRoot ENDP

ALIGN 16
_CrtSquareRootFloat PROC
            movss   xmm0, DWORD PTR [esp + 4]
            sqrtss  xmm0, xmm0
            movss   DWORD PTR [esp + 4], xmm0
            fld     DWORD PTR [esp + 4]
            ret
_CrtSquareRootFloat ENDP

ROUNDING MACRO Name, Mode, Body
            LOCAL   Portable, Done
ALIGN 16
Name PROC
            movsd   xmm0, QWORD PTR [esp + 4]
            cmp     DWORD PTR [CrtSimdLevel], 2
            jb      Portable
            roundsd xmm0, xmm0, Mode
            jmp     Done
Portable:
            LARGE_CHECK Done
            Body
Done:
            movsd   QWORD PTR [esp + 4], xmm0
            fld     QWORD PTR [esp + 4]
            ret
Name ENDP
ENDM

ENDIF

IFDEF RAX
ROUNDING    CrtFloor, 9, FLOOR_BODY
ROUNDING    CrtCeil, 10, CEIL_BODY
ROUNDING    CrtTrunc, 11, TRUNC_BODY
ROUNDING    CrtRint, 4, RINT_BODY
ELSE
ROUNDING    _CrtFloor, 9, FLOOR_BODY
ROUNDING    _CrtCeil, 10, CEIL_BODY
ROUNDING    _CrtTrunc, 11, TRUNC_BODY
ROUNDING    _CrtRint, 4, RINT_BODY
ENDIF

            END
