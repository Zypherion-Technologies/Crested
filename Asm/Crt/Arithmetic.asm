IFNDEF RAX

        .686P
        .XMM
        .model flat

        PUBLIC  __tls_array
__tls_array EQU 2Ch

        EXTERN  _acos:PROC
        EXTERN  _asin:PROC
        EXTERN  _atan:PROC
        EXTERN  _atan2:PROC
        EXTERN  _cos:PROC
        EXTERN  _cosh:PROC
        EXTERN  _exp:PROC
        EXTERN  _fmod:PROC
        EXTERN  _log:PROC
        EXTERN  _log10:PROC
        EXTERN  _pow:PROC
        EXTERN  _sin:PROC
        EXTERN  _sinh:PROC
        EXTERN  _sqrt:PROC
        EXTERN  _tan:PROC
        EXTERN  _tanh:PROC

        .const

ALIGN 8
TwoTo31     QWORD   41E0000000000000h
TwoTo63     QWORD   43E0000000000000h

        .code

__allmul PROC
        mov     eax, [esp + 8]
        mov     ecx, [esp + 16]
        or      ecx, eax
        mov     ecx, [esp + 12]
        jnz     MultiplyWide

        mov     eax, [esp + 4]
        mul     ecx
        ret     16

MultiplyWide:
        push    ebx
        mul     ecx
        mov     ebx, eax
        mov     eax, [esp + 8]
        mul     dword ptr [esp + 20]
        add     ebx, eax
        mov     eax, [esp + 8]
        mul     ecx
        add     edx, ebx
        pop     ebx
        ret     16
__allmul ENDP

__aulldiv PROC
        push    ebx
        push    esi

        mov     eax, [esp + 24]
        or      eax, eax
        jnz     DivideWide

        mov     ecx, [esp + 20]
        mov     eax, [esp + 16]
        xor     edx, edx
        div     ecx
        mov     ebx, eax
        mov     eax, [esp + 12]
        div     ecx
        mov     edx, ebx
        jmp     DivideDone

DivideWide:
        mov     ecx, eax
        mov     ebx, [esp + 20]
        mov     edx, [esp + 16]
        mov     eax, [esp + 12]

DivideShift:
        shr     ecx, 1
        rcr     ebx, 1
        shr     edx, 1
        rcr     eax, 1
        or      ecx, ecx
        jnz     DivideShift

        div     ebx
        mov     esi, eax

        mul     dword ptr [esp + 24]
        mov     ecx, eax
        mov     eax, [esp + 20]
        mul     esi
        add     edx, ecx
        jc      DivideAdjust
        cmp     edx, [esp + 16]
        ja      DivideAdjust
        jb      DivideExact
        cmp     eax, [esp + 12]
        jbe     DivideExact

DivideAdjust:
        dec     esi

DivideExact:
        xor     edx, edx
        mov     eax, esi

DivideDone:
        pop     esi
        pop     ebx
        ret     16
__aulldiv ENDP

__aullrem PROC
        push    ebx

        mov     eax, [esp + 20]
        or      eax, eax
        jnz     RemainderWide

        mov     ecx, [esp + 16]
        mov     eax, [esp + 12]
        xor     edx, edx
        div     ecx
        mov     eax, [esp + 8]
        div     ecx
        mov     eax, edx
        xor     edx, edx
        jmp     RemainderDone

RemainderWide:
        mov     ecx, eax
        mov     ebx, [esp + 16]
        mov     edx, [esp + 12]
        mov     eax, [esp + 8]

RemainderShift:
        shr     ecx, 1
        rcr     ebx, 1
        shr     edx, 1
        rcr     eax, 1
        or      ecx, ecx
        jnz     RemainderShift

        div     ebx
        mov     ecx, eax

        mul     dword ptr [esp + 20]
        xchg    ecx, eax
        mul     dword ptr [esp + 16]
        add     edx, ecx
        jc      RemainderAdjust
        cmp     edx, [esp + 12]
        ja      RemainderAdjust
        jb      RemainderExact
        cmp     eax, [esp + 8]
        jbe     RemainderExact

RemainderAdjust:
        sub     eax, [esp + 16]
        sbb     edx, [esp + 20]

RemainderExact:
        sub     eax, [esp + 8]
        sbb     edx, [esp + 12]
        neg     edx
        neg     eax
        sbb     edx, 0

RemainderDone:
        pop     ebx
        ret     16
__aullrem ENDP

__alldiv PROC
        push    edi
        push    ebx

        xor     edi, edi

        mov     eax, [esp + 16]
        or      eax, eax
        jge     DividendPositive
        xor     edi, 1
        mov     edx, [esp + 12]
        neg     eax
        neg     edx
        sbb     eax, 0
        mov     [esp + 16], eax
        mov     [esp + 12], edx

DividendPositive:
        mov     eax, [esp + 24]
        or      eax, eax
        jge     DivisorPositive
        xor     edi, 1
        mov     edx, [esp + 20]
        neg     eax
        neg     edx
        sbb     eax, 0
        mov     [esp + 24], eax
        mov     [esp + 20], edx

DivisorPositive:
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        call    __aulldiv

        or      edi, edi
        jz      QuotientDone
        neg     edx
        neg     eax
        sbb     edx, 0

QuotientDone:
        pop     ebx
        pop     edi
        ret     16
__alldiv ENDP

__allrem PROC
        push    edi
        push    ebx

        xor     edi, edi

        mov     eax, [esp + 16]
        or      eax, eax
        jge     RemainderDividendPositive
        mov     edi, 1
        mov     edx, [esp + 12]
        neg     eax
        neg     edx
        sbb     eax, 0
        mov     [esp + 16], eax
        mov     [esp + 12], edx

RemainderDividendPositive:
        mov     eax, [esp + 24]
        or      eax, eax
        jge     RemainderDivisorPositive
        mov     edx, [esp + 20]
        neg     eax
        neg     edx
        sbb     eax, 0
        mov     [esp + 24], eax
        mov     [esp + 20], edx

RemainderDivisorPositive:
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        call    __aullrem

        or      edi, edi
        jz      SignedRemainderDone
        neg     edx
        neg     eax
        sbb     edx, 0

SignedRemainderDone:
        pop     ebx
        pop     edi
        ret     16
__allrem ENDP

__aulldvrm PROC
        push    esi
        push    edi

        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        call    __aullrem
        mov     esi, eax
        mov     edi, edx

        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        call    __aulldiv
        mov     ecx, esi
        mov     ebx, edi

        pop     edi
        pop     esi
        ret     16
__aulldvrm ENDP

__alldvrm PROC
        push    esi
        push    edi

        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        call    __allrem
        mov     esi, eax
        mov     edi, edx

        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        push    dword ptr [esp + 24]
        call    __alldiv
        mov     ecx, esi
        mov     ebx, edi

        pop     edi
        pop     esi
        ret     16
__alldvrm ENDP

__allshl PROC
        cmp     cl, 64
        jae     ShiftLeftZero
        cmp     cl, 32
        jae     ShiftLeftWide
        shld    edx, eax, cl
        shl     eax, cl
        ret

ShiftLeftWide:
        mov     edx, eax
        xor     eax, eax
        and     cl, 31
        shl     edx, cl
        ret

ShiftLeftZero:
        xor     eax, eax
        xor     edx, edx
        ret
__allshl ENDP

__aullshr PROC
        cmp     cl, 64
        jae     ShiftRightZero
        cmp     cl, 32
        jae     ShiftRightWide
        shrd    eax, edx, cl
        shr     edx, cl
        ret

ShiftRightWide:
        mov     eax, edx
        xor     edx, edx
        and     cl, 31
        shr     eax, cl
        ret

ShiftRightZero:
        xor     eax, eax
        xor     edx, edx
        ret
__aullshr ENDP

__allshr PROC
        cmp     cl, 64
        jae     ShiftSignedFill
        cmp     cl, 32
        jae     ShiftSignedWide
        shrd    eax, edx, cl
        sar     edx, cl
        ret

ShiftSignedWide:
        mov     eax, edx
        sar     edx, 31
        and     cl, 31
        sar     eax, cl
        ret

ShiftSignedFill:
        sar     edx, 31
        mov     eax, edx
        ret
__allshr ENDP

LoadUnsigned PROC
        test    edx, edx
        js      LoadHalved
        push    edx
        push    ecx
        fild    QWORD PTR [esp]
        add     esp, 8
        ret

LoadHalved:
        mov     eax, ecx
        and     eax, 1
        shrd    ecx, edx, 1
        shr     edx, 1
        or      ecx, eax
        push    edx
        push    ecx
        fild    QWORD PTR [esp]
        add     esp, 8
        fld1
        fxch    st(1)
        fscale
        fstp    st(1)
        ret
LoadUnsigned ENDP

__ltod3 PROC
        push    edx
        push    ecx
        fild    QWORD PTR [esp]
        fstp    QWORD PTR [esp]
        movsd   xmm0, QWORD PTR [esp]
        add     esp, 8
        ret
__ltod3 ENDP

__ultod3 PROC
        call    LoadUnsigned
        sub     esp, 8
        fstp    QWORD PTR [esp]
        movsd   xmm0, QWORD PTR [esp]
        add     esp, 8
        ret
__ultod3 ENDP

__ltof3 PROC
        push    edx
        push    ecx
        fild    QWORD PTR [esp]
        fstp    DWORD PTR [esp]
        movss   xmm0, DWORD PTR [esp]
        add     esp, 8
        ret
__ltof3 ENDP

__ultof3 PROC
        call    LoadUnsigned
        sub     esp, 4
        fstp    DWORD PTR [esp]
        movss   xmm0, DWORD PTR [esp]
        add     esp, 4
        ret
__ultof3 ENDP

__dtol3 PROC
        sub     esp, 12
        movsd   QWORD PTR [esp], xmm0
        fld     QWORD PTR [esp]
        fnstcw  WORD PTR [esp + 8]
        movzx   eax, WORD PTR [esp + 8]
        or      eax, 0C00h
        mov     WORD PTR [esp + 10], ax
        fldcw   WORD PTR [esp + 10]
        fistp   QWORD PTR [esp]
        fldcw   WORD PTR [esp + 8]
        mov     eax, DWORD PTR [esp]
        mov     edx, DWORD PTR [esp + 4]
        add     esp, 12
        ret
__dtol3 ENDP

__dtoul3 PROC
        comisd  xmm0, QWORD PTR [TwoTo63]
        jb      __dtol3
        subsd   xmm0, QWORD PTR [TwoTo63]
        call    __dtol3
        xor     edx, 80000000h
        ret
__dtoul3 ENDP

__dtoui3 PROC
        comisd  xmm0, QWORD PTR [TwoTo31]
        jae     UnsignedHigh
        cvttsd2si eax, xmm0
        ret

UnsignedHigh:
        subsd   xmm0, QWORD PTR [TwoTo31]
        cvttsd2si eax, xmm0
        add     eax, 80000000h
        ret
__dtoui3 ENDP

__ftol3 PROC
        cvtss2sd xmm0, xmm0
        jmp     __dtol3
__ftol3 ENDP

__dtoul3_legacy PROC
        jmp     __dtoul3
__dtoul3_legacy ENDP

__dtoui3_legacy PROC
        jmp     __dtoui3
__dtoui3_legacy ENDP

__ftoul3_legacy PROC
        cvtss2sd xmm0, xmm0
        jmp     __dtoul3
__ftoul3_legacy ENDP

__ftoui3_legacy PROC
        cvtss2sd xmm0, xmm0
        jmp     __dtoui3
__ftoui3_legacy ENDP

__ftoul3 PROC
        cvtss2sd xmm0, xmm0
        jmp     __dtoul3
__ftoul3 ENDP

__ftoui3 PROC
        cvtss2sd xmm0, xmm0
        jmp     __dtoui3
__ftoui3 ENDP

SSE2_UNARY MACRO Name, Target
Name PROC
        sub     esp, 8
        movsd   QWORD PTR [esp], xmm0
        call    Target
        fstp    QWORD PTR [esp]
        movsd   xmm0, QWORD PTR [esp]
        add     esp, 8
        ret
Name ENDP
ENDM

SSE2_BINARY MACRO Name, Target
Name PROC
        sub     esp, 16
        movsd   QWORD PTR [esp], xmm0
        movsd   QWORD PTR [esp + 8], xmm1
        call    Target
        fstp    QWORD PTR [esp]
        movsd   xmm0, QWORD PTR [esp]
        add     esp, 16
        ret
Name ENDP
ENDM

X87_UNARY MACRO Name, Target
Name PROC
        sub     esp, 8
        fstp    QWORD PTR [esp]
        call    Target
        add     esp, 8
        ret
Name ENDP
ENDM

X87_BINARY MACRO Name, Target
Name PROC
        sub     esp, 16
        fstp    QWORD PTR [esp + 8]
        fstp    QWORD PTR [esp]
        call    Target
        add     esp, 16
        ret
Name ENDP
ENDM

SSE2_UNARY  __libm_sse2_acos_precise, _acos
SSE2_UNARY  __libm_sse2_asin_precise, _asin
SSE2_UNARY  __libm_sse2_atan_precise, _atan
SSE2_BINARY __libm_sse2_atan2_precise, _atan2
SSE2_UNARY  __libm_sse2_cos_precise, _cos
SSE2_UNARY  __libm_sse2_exp_precise, _exp
SSE2_UNARY  __libm_sse2_log_precise, _log
SSE2_UNARY  __libm_sse2_log10_precise, _log10
SSE2_BINARY __libm_sse2_pow_precise, _pow
SSE2_UNARY  __libm_sse2_sin_precise, _sin
SSE2_UNARY  __libm_sse2_sqrt_precise, _sqrt
SSE2_UNARY  __libm_sse2_tan_precise, _tan

X87_UNARY   __CIacos, _acos
X87_UNARY   __CIasin, _asin
X87_UNARY   __CIatan, _atan
X87_BINARY  __CIatan2, _atan2
X87_UNARY   __CIcos, _cos
X87_UNARY   __CIcosh, _cosh
X87_UNARY   __CIexp, _exp
X87_BINARY  __CIfmod, _fmod
X87_UNARY   __CIlog, _log
X87_UNARY   __CIlog10, _log10
X87_BINARY  __CIpow, _pow
X87_UNARY   __CIsin, _sin
X87_UNARY   __CIsinh, _sinh
X87_UNARY   __CIsqrt, _sqrt
X87_UNARY   __CItan, _tan
X87_UNARY   __CItanh, _tanh

ENDIF

        END
