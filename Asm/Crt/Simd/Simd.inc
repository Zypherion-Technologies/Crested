IFDEF RAX

A0          TEXTEQU <rcx>
A1          TEXTEQU <rdx>
A2          TEXTEQU <r8>
A3          TEXTEQU <r9>
RV          TEXTEQU <rax>
T1          TEXTEQU <r10>
T2          TEXTEQU <r11>
D0          TEXTEQU <ecx>
D1          TEXTEQU <edx>
D2          TEXTEQU <r8d>
D3          TEXTEQU <r9d>
DV          TEXTEQU <eax>
E1          TEXTEQU <r10d>
E2          TEXTEQU <r11d>
W1          TEXTEQU <r10w>
W2          TEXTEQU <r11w>
B2          TEXTEQU <r8b>

ELSE

            .686P
            .XMM
            .model flat

A0          TEXTEQU <ecx>
A1          TEXTEQU <edx>
A2          TEXTEQU <ebx>
A3          TEXTEQU <esi>
RV          TEXTEQU <eax>
T1          TEXTEQU <edi>
T2          TEXTEQU <ebp>
D0          TEXTEQU <ecx>
D1          TEXTEQU <edx>
D2          TEXTEQU <ebx>
D3          TEXTEQU <esi>
DV          TEXTEQU <eax>
E1          TEXTEQU <edi>
E2          TEXTEQU <ebp>
W1          TEXTEQU <di>
W2          TEXTEQU <bp>
B2          TEXTEQU <bl>

ENDIF

IFNDEF ALIGNED_COPY_THRESHOLD
ALIGNED_COPY_THRESHOLD = 1024
ENDIF
IFNDEF NONTEMPORAL_THRESHOLD
NONTEMPORAL_THRESHOLD = 400000h
ENDIF

X0          TEXTEQU <xmm0>
X1          TEXTEQU <xmm1>
X2          TEXTEQU <xmm2>
X3          TEXTEQU <xmm3>
X4          TEXTEQU <xmm4>
X5          TEXTEQU <xmm5>

USE_SSE2 MACRO
VW          = 16
MASKALL     = 0FFFFh
V0          TEXTEQU <xmm0>
V1          TEXTEQU <xmm1>
V2          TEXTEQU <xmm2>
V3          TEXTEQU <xmm3>
V4          TEXTEQU <xmm4>
V5          TEXTEQU <xmm5>
ENDM

USE_AVX2 MACRO
VW          = 32
MASKALL     = 0FFFFFFFFh
V0          TEXTEQU <ymm0>
V1          TEXTEQU <ymm1>
V2          TEXTEQU <ymm2>
V3          TEXTEQU <ymm3>
V4          TEXTEQU <ymm4>
V5          TEXTEQU <ymm5>
ENDM

FUNCTION_BEGIN MACRO Name:REQ, ArgumentCount:REQ
            ALIGN   16
Name PROC
IFNDEF RAX
            push    ebx
            push    esi
            push    edi
            push    ebp
            mov     ecx, [esp + 20]
    IF ArgumentCount GE 2
            mov     edx, [esp + 24]
    ENDIF
    IF ArgumentCount GE 3
            mov     ebx, [esp + 28]
    ENDIF
    IF ArgumentCount GE 4
            mov     esi, [esp + 32]
    ENDIF
ENDIF
ENDM

FUNCTION_RETURN MACRO
IFNDEF RAX
            pop     ebp
            pop     edi
            pop     esi
            pop     ebx
ENDIF
            ret
ENDM

VECTOR_RETURN MACRO
    IF VW EQ 32
            vzeroupper
    ENDIF
            FUNCTION_RETURN
ENDM

VECTOR_CLEAN MACRO
    IF VW EQ 32
            vzeroupper
    ENDIF
ENDM

VLOADU MACRO Register:REQ, Memory:REQ
    IF VW EQ 32
            vmovdqu Register, YMMWORD PTR Memory
    ELSE
            movdqu  Register, XMMWORD PTR Memory
    ENDIF
ENDM

VLOADA MACRO Register:REQ, Memory:REQ
    IF VW EQ 32
            vmovdqa Register, YMMWORD PTR Memory
    ELSE
            movdqa  Register, XMMWORD PTR Memory
    ENDIF
ENDM

VSTOREU MACRO Memory:REQ, Register:REQ
    IF VW EQ 32
            vmovdqu YMMWORD PTR Memory, Register
    ELSE
            movdqu  XMMWORD PTR Memory, Register
    ENDIF
ENDM

VSTOREA MACRO Memory:REQ, Register:REQ
    IF VW EQ 32
            vmovdqa YMMWORD PTR Memory, Register
    ELSE
            movdqa  XMMWORD PTR Memory, Register
    ENDIF
ENDM

VSTORENT MACRO Memory:REQ, Register:REQ
    IF VW EQ 32
            vmovntdq YMMWORD PTR Memory, Register
    ELSE
            movntdq XMMWORD PTR Memory, Register
    ENDIF
ENDM

VCOPY MACRO Destination:REQ, Source:REQ
    IF VW EQ 32
            vmovdqa Destination, Source
    ELSE
            movdqa  Destination, Source
    ENDIF
ENDM

VBINARY MACRO Operation:REQ, Destination:REQ, Source:REQ
    IF VW EQ 32
            v&Operation Destination, Destination, Source
    ELSE
            Operation Destination, Source
    ENDIF
ENDM

VCMPEQ MACRO Unit:REQ, Destination:REQ, Source:REQ
    IF Unit EQ 1
            VBINARY pcmpeqb, Destination, Source
    ELSE
            VBINARY pcmpeqw, Destination, Source
    ENDIF
ENDM

VMASK MACRO Destination:REQ, Source:REQ
    IF VW EQ 32
            vpmovmskb Destination, Source
    ELSE
            pmovmskb Destination, Source
    ENDIF
ENDM

VZERO MACRO Register:REQ
    VBINARY pxor, Register, Register
ENDM

VBROADCAST MACRO Unit:REQ, Target:REQ, LowTarget:REQ, Source:REQ
    IF VW EQ 32
            vmovd   LowTarget, Source
        IF Unit EQ 1
            vpbroadcastb Target, LowTarget
        ELSE
            vpbroadcastw Target, LowTarget
        ENDIF
    ELSE
            movd    LowTarget, Source
        IF Unit EQ 1
            punpcklbw LowTarget, LowTarget
        ENDIF
            pshuflw LowTarget, LowTarget, 0
            pshufd  LowTarget, LowTarget, 0
    ENDIF
ENDM

FIND_INDEX MACRO Name:REQ, Unit:REQ
            LOCAL Scalar, ScalarLoop, ScalarDone, Saturate, HaveEnd, FirstAligned, Next, AlignLoop, GroupLoop, GroupFound, FoundAtCursor, FoundAtBase, Finish, NotFound, Done
FUNCTION_BEGIN Name, 3
            mov     RV, A2
            test    A2, A2
            jz      Done
    IF Unit EQ 2
            test    D0, 1
            jnz     Scalar
            mov     T2, A2
            add     T2, T2
            jc      Saturate
            add     T2, A0
            jnc     HaveEnd
    ELSE
            mov     T2, A2
            add     T2, A0
            jnc     HaveEnd
    ENDIF
Saturate:
            mov     T2, -1
HaveEnd:
            VBROADCAST Unit, V1, X1, D1
            mov     DV, D0
            and     DV, 0FFFh
            cmp     DV, 1000h - VW
            ja      FirstAligned
            VLOADU  V0, [A0]
            VCMPEQ  Unit, V0, V1
            VMASK   DV, V0
            test    DV, DV
            jnz     FoundAtBase
            lea     T1, [A0 + VW]
            and     T1, -VW
            jmp     Next
FirstAligned:
            mov     T1, A0
            and     T1, -VW
            VLOADA  V0, [T1]
            VCMPEQ  Unit, V0, V1
            VMASK   DV, V0
            mov     A3, A0
            and     D0, VW - 1
            shr     DV, cl
            mov     A0, A3
            test    DV, DV
            jnz     FoundAtBase
            add     T1, VW
Next:
            cmp     T1, T2
            jae     NotFound
AlignLoop:
            test    E1, VW * 4 - 1
            jz      GroupLoop
            VLOADA  V0, [T1]
            VCMPEQ  Unit, V0, V1
            VMASK   DV, V0
            test    DV, DV
            jnz     FoundAtCursor
            add     T1, VW
            cmp     T1, T2
            jb      AlignLoop
            jmp     NotFound
GroupLoop:
            VLOADA  V0, [T1]
            VLOADA  V2, [T1 + VW]
            VLOADA  V3, [T1 + VW * 2]
            VLOADA  V4, [T1 + VW * 3]
            VCMPEQ  Unit, V0, V1
            VCMPEQ  Unit, V2, V1
            VCMPEQ  Unit, V3, V1
            VCMPEQ  Unit, V4, V1
            VCOPY   V5, V0
            VBINARY por, V5, V2
            VBINARY por, V5, V3
            VBINARY por, V5, V4
            VMASK   DV, V5
            test    DV, DV
            jnz     GroupFound
            add     T1, VW * 4
            cmp     T1, T2
            jb      GroupLoop
            jmp     NotFound
GroupFound:
            VMASK   DV, V0
            test    DV, DV
            jnz     FoundAtCursor
            add     T1, VW
            VMASK   DV, V2
            test    DV, DV
            jnz     FoundAtCursor
            add     T1, VW
            VMASK   DV, V3
            test    DV, DV
            jnz     FoundAtCursor
            add     T1, VW
            VMASK   DV, V4
FoundAtCursor:
            bsf     DV, DV
            add     RV, T1
            sub     RV, A0
            jmp     Finish
FoundAtBase:
            bsf     DV, DV
Finish:
            sub     T2, A0
            cmp     RV, T2
            jae     NotFound
    IF Unit EQ 2
            shr     RV, 1
    ENDIF
            VECTOR_RETURN
NotFound:
            mov     RV, A2
            VECTOR_RETURN
Scalar:
            xor     RV, RV
ScalarLoop:
            cmp     WORD PTR [A0 + RV * 2], dx
            je      ScalarDone
            inc     RV
            cmp     RV, A2
            jb      ScalarLoop
ScalarDone:
Done:
            FUNCTION_RETURN
Name ENDP
ENDM

FIND_LAST MACRO Name:REQ, Unit:REQ
            LOCAL VectorLoop, Clamp, Found, NotFound, SmallSize, SmallLoop, SmallFound, Done
FUNCTION_BEGIN Name, 3
            mov     RV, A2
            test    A2, A2
            jz      Done
            mov     T2, A2
    IF Unit EQ 2
            add     T2, T2
    ENDIF
            cmp     T2, VW
            jb      SmallSize
            VBROADCAST Unit, V1, X1, D1
            lea     T1, [A0 + T2 - VW]
VectorLoop:
            VLOADU  V0, [T1]
            VCMPEQ  Unit, V0, V1
            VMASK   DV, V0
            test    DV, DV
            jnz     Found
            cmp     T1, A0
            je      NotFound
            sub     T1, VW
            cmp     T1, A0
            jae     VectorLoop
Clamp:
            mov     T1, A0
            jmp     VectorLoop
Found:
            bsr     DV, DV
    IF Unit EQ 2
            and     DV, -2
    ENDIF
            add     RV, T1
            sub     RV, A0
    IF Unit EQ 2
            shr     RV, 1
    ENDIF
            VECTOR_RETURN
NotFound:
            mov     RV, A2
            VECTOR_RETURN
SmallSize:
            mov     RV, A2
SmallLoop:
            dec     RV
    IF Unit EQ 1
            cmp     BYTE PTR [A0 + RV], dl
    ELSE
            cmp     WORD PTR [A0 + RV * 2], dx
    ENDIF
            je      SmallFound
            test    RV, RV
            jnz     SmallLoop
            mov     RV, A2
SmallFound:
Done:
            FUNCTION_RETURN
Name ENDP
ENDM

SCAN_HITS MACRO Unit:REQ, StopAtCharacter:REQ, VectorStep:REQ
    IF StopAtCharacter EQ 0
            VCMPEQ  Unit, VectorStep, V1
    ELSEIF Unit EQ 1
            VCOPY   V4, VectorStep
            VBINARY pxor, V4, V2
            VBINARY pminub, VectorStep, V4
            VCMPEQ  1, VectorStep, V1
    ELSE
            VCOPY   V4, VectorStep
            VCMPEQ  2, V4, V2
            VCMPEQ  2, VectorStep, V1
            VBINARY por, VectorStep, V4
    ENDIF
ENDM

SCAN_TERMINATOR MACRO Name:REQ, Unit:REQ, StopAtCharacter:REQ
            LOCAL Scalar, ScalarLoop, ScalarFound, FirstAligned, AlignLoop, GroupLoop, GroupFound, FoundAtCursor, FoundAtBase, Finish
    IF StopAtCharacter EQ 0
GROUP_VECTORS = 4
FUNCTION_BEGIN Name, 1
    ELSE
GROUP_VECTORS = 2
FUNCTION_BEGIN Name, 2
    ENDIF
    IF Unit EQ 2
            test    D0, 1
            jnz     Scalar
    ENDIF
            VZERO   V1
    IF StopAtCharacter NE 0
            VBROADCAST Unit, V2, X2, D1
    ENDIF
            mov     DV, D0
            and     DV, 0FFFh
            cmp     DV, 1000h - VW
            ja      FirstAligned
            VLOADU  V0, [A0]
            SCAN_HITS Unit, StopAtCharacter, V0
            VMASK   DV, V0
            test    DV, DV
            jnz     FoundAtBase
            lea     T1, [A0 + VW]
            and     T1, -VW
            jmp     AlignLoop
FirstAligned:
            mov     T1, A0
            and     T1, -VW
            VLOADA  V0, [T1]
            SCAN_HITS Unit, StopAtCharacter, V0
            VMASK   DV, V0
            mov     A3, A0
            and     D0, VW - 1
            shr     DV, cl
            mov     A0, A3
            test    DV, DV
            jnz     FoundAtBase
            add     T1, VW
AlignLoop:
            test    E1, VW * GROUP_VECTORS - 1
            jz      GroupLoop
            VLOADA  V0, [T1]
            SCAN_HITS Unit, StopAtCharacter, V0
            VMASK   DV, V0
            test    DV, DV
            jnz     FoundAtCursor
            add     T1, VW
            jmp     AlignLoop
GroupLoop:
    IF StopAtCharacter EQ 0
            VLOADA  V0, [T1]
            VLOADA  V3, [T1 + VW]
            VLOADA  V4, [T1 + VW * 2]
            VLOADA  V5, [T1 + VW * 3]
        IF Unit EQ 1
            VBINARY pminub, V0, V3
            VBINARY pminub, V4, V5
            VBINARY pminub, V0, V4
            VCMPEQ  1, V0, V1
        ELSE
            VCMPEQ  2, V0, V1
            VCMPEQ  2, V3, V1
            VCMPEQ  2, V4, V1
            VCMPEQ  2, V5, V1
            VBINARY por, V0, V3
            VBINARY por, V4, V5
            VBINARY por, V0, V4
        ENDIF
    ELSE
            VLOADA  V0, [T1]
            VLOADA  V3, [T1 + VW]
        IF Unit EQ 1
            VCOPY   V4, V0
            VBINARY pxor, V4, V2
            VBINARY pminub, V4, V0
            VCOPY   V5, V3
            VBINARY pxor, V5, V2
            VBINARY pminub, V5, V3
            VBINARY pminub, V4, V5
            VCMPEQ  1, V4, V1
            VCOPY   V0, V4
        ELSE
            VCOPY   V4, V0
            VCMPEQ  2, V4, V2
            VCMPEQ  2, V0, V1
            VBINARY por, V0, V4
            VCOPY   V5, V3
            VCMPEQ  2, V5, V2
            VCMPEQ  2, V3, V1
            VBINARY por, V3, V5
            VBINARY por, V0, V3
        ENDIF
    ENDIF
            VMASK   DV, V0
            test    DV, DV
            jnz     GroupFound
            add     T1, VW * GROUP_VECTORS
            jmp     GroupLoop
GroupFound:
            VLOADA  V0, [T1]
            SCAN_HITS Unit, StopAtCharacter, V0
            VMASK   DV, V0
            test    DV, DV
            jnz     FoundAtCursor
            add     T1, VW
            jmp     GroupFound
FoundAtCursor:
            bsf     DV, DV
            add     RV, T1
            jmp     Finish
FoundAtBase:
            bsf     DV, DV
            add     RV, A0
Finish:
    IF StopAtCharacter EQ 0
            sub     RV, A0
        IF Unit EQ 2
            shr     RV, 1
        ENDIF
    ENDIF
            VECTOR_RETURN
Scalar:
            mov     RV, A0
ScalarLoop:
            movzx   E2, WORD PTR [RV]
            test    E2, E2
            jz      ScalarFound
    IF StopAtCharacter NE 0
            cmp     W2, dx
            je      ScalarFound
    ENDIF
            add     RV, 2
            jmp     ScalarLoop
ScalarFound:
    IF StopAtCharacter EQ 0
            sub     RV, A0
            shr     RV, 1
    ENDIF
            FUNCTION_RETURN
Name ENDP
ENDM

COMPARE_STRINGS MACRO Name:REQ, Unit:REQ
            LOCAL Again, VectorFound, ScalarStep, Different, Equal
FUNCTION_BEGIN Name, 3
            VZERO   V1
            xor     T1, T1
Again:
            cmp     T1, A2
            jae     Equal
            mov     T2, A2
            sub     T2, T1
            cmp     T2, VW / Unit
            jb      ScalarStep
            lea     RV, [A0 + T1 * Unit]
            and     DV, 0FFFh
            cmp     DV, 1000h - VW
            ja      ScalarStep
            lea     RV, [A1 + T1 * Unit]
            and     DV, 0FFFh
            cmp     DV, 1000h - VW
            ja      ScalarStep
            VLOADU  V0, [A0 + T1 * Unit]
            VLOADU  V3, [A1 + T1 * Unit]
            VCMPEQ  Unit, V3, V0
            VCMPEQ  Unit, V0, V1
            VMASK   DV, V3
            xor     DV, MASKALL
            VMASK   E2, V0
            or      DV, E2
            jnz     VectorFound
            add     T1, VW / Unit
            jmp     Again
VectorFound:
            bsf     DV, DV
    IF Unit EQ 2
            shr     DV, 1
    ENDIF
            add     T1, RV
ScalarStep:
    IF Unit EQ 1
            movzx   DV, BYTE PTR [A0 + T1]
            movzx   E2, BYTE PTR [A1 + T1]
    ELSE
            movzx   DV, WORD PTR [A0 + T1 * 2]
            movzx   E2, WORD PTR [A1 + T1 * 2]
    ENDIF
            cmp     DV, E2
            jne     Different
            test    DV, DV
            jz      Equal
            inc     T1
            jmp     Again
Different:
            sbb     DV, DV
            or      DV, 1
            VECTOR_RETURN
Equal:
            xor     DV, DV
            VECTOR_RETURN
Name ENDP
ENDM

COMPARE_BYTES MACRO Name:REQ
            LOCAL SmallSize, GroupStep, SingleStep, TailStep, Found, Equal, Below16, WordStep, WordsDifferent, ByteStep, BytesLoop, Vector16, WordsDifferent32, WordsLoop, WordsEqual, BytesEqual
FUNCTION_BEGIN Name, 3
            cmp     A2, VW
            jb      SmallSize
            xor     T1, T1
            cmp     A2, VW * 2
            ja      GroupStep
            VLOADU  V0, [A0]
            VLOADU  V3, [A1]
            VCMPEQ  1, V0, V3
            VMASK   DV, V0
            xor     DV, MASKALL
            jnz     Found
            mov     T1, A2
            sub     T1, VW
            VLOADU  V0, [A0 + T1]
            VLOADU  V3, [A1 + T1]
            VCMPEQ  1, V0, V3
            VMASK   DV, V0
            xor     DV, MASKALL
            jz      Equal
            jmp     Found
    IF VW EQ 32
GroupStep:
            mov     T2, A2
            sub     T2, T1
            cmp     T2, VW * 4
            jb      SingleStep
            vmovdqu V0, YMMWORD PTR [A0 + T1]
            vmovdqu V2, YMMWORD PTR [A0 + T1 + VW]
            vmovdqu V3, YMMWORD PTR [A0 + T1 + VW * 2]
            vmovdqu V4, YMMWORD PTR [A0 + T1 + VW * 3]
            vpcmpeqb V0, V0, YMMWORD PTR [A1 + T1]
            vpcmpeqb V2, V2, YMMWORD PTR [A1 + T1 + VW]
            vpcmpeqb V3, V3, YMMWORD PTR [A1 + T1 + VW * 2]
            vpcmpeqb V4, V4, YMMWORD PTR [A1 + T1 + VW * 3]
            vpand   V0, V0, V2
            vpand   V3, V3, V4
            vpand   V0, V0, V3
            vpmovmskb DV, V0
            cmp     DV, MASKALL
            jne     SingleStep
            add     T1, VW * 4
            jmp     GroupStep
    ELSE
GroupStep:
            mov     T2, A2
            sub     T2, T1
            cmp     T2, VW * 2
            jb      SingleStep
            movdqu  V0, [A0 + T1]
            movdqu  V2, [A0 + T1 + VW]
            movdqu  V3, [A1 + T1]
            movdqu  V4, [A1 + T1 + VW]
            pcmpeqb V0, V3
            pcmpeqb V2, V4
            pand    V0, V2
            pmovmskb DV, V0
            cmp     DV, MASKALL
            jne     SingleStep
            add     T1, VW * 2
            jmp     GroupStep
    ENDIF
SingleStep:
            mov     T2, A2
            sub     T2, T1
            cmp     T2, VW
            jb      TailStep
            VLOADU  V0, [A0 + T1]
            VLOADU  V3, [A1 + T1]
            VCMPEQ  1, V0, V3
            VMASK   DV, V0
            xor     DV, MASKALL
            jnz     Found
            add     T1, VW
            jmp     SingleStep
TailStep:
            cmp     T1, A2
            je      Equal
            mov     T1, A2
            sub     T1, VW
            VLOADU  V0, [A0 + T1]
            VLOADU  V3, [A1 + T1]
            VCMPEQ  1, V0, V3
            VMASK   DV, V0
            xor     DV, MASKALL
            jz      Equal
Found:
            bsf     DV, DV
            add     T1, RV
            movzx   DV, BYTE PTR [A0 + T1]
            movzx   E2, BYTE PTR [A1 + T1]
            cmp     DV, E2
            sbb     DV, DV
            or      DV, 1
            VECTOR_RETURN
Equal:
            xor     DV, DV
            VECTOR_RETURN
SmallSize:
    IF VW EQ 32
            cmp     A2, 16
            jb      Below16
            movdqu  xmm0, [A0]
            movdqu  xmm3, [A1]
            pcmpeqb xmm0, xmm3
            pmovmskb DV, xmm0
            xor     DV, 0FFFFh
            jz      Vector16
            xor     T1, T1
            jmp     Found
Vector16:
            mov     T1, A2
            sub     T1, 16
            movdqu  xmm0, [A0 + T1]
            movdqu  xmm3, [A1 + T1]
            pcmpeqb xmm0, xmm3
            pmovmskb DV, xmm0
            xor     DV, 0FFFFh
            jz      Equal
            jmp     Found
Below16:
    ENDIF
IFDEF RAX
            cmp     A2, 8
            jb      WordStep
            mov     RV, [A0]
            mov     T2, [A1]
            cmp     RV, T2
            jne     WordsDifferent
            mov     RV, [A0 + A2 - 8]
            mov     T2, [A1 + A2 - 8]
            cmp     RV, T2
            jne     WordsDifferent
            xor     DV, DV
            FUNCTION_RETURN
WordsDifferent:
            bswap   RV
            bswap   T2
            cmp     RV, T2
            sbb     DV, DV
            or      DV, 1
            FUNCTION_RETURN
WordStep:
            cmp     A2, 4
            jb      ByteStep
            mov     DV, [A0]
            mov     E2, [A1]
            cmp     DV, E2
            jne     WordsDifferent32
            mov     DV, [A0 + A2 - 4]
            mov     E2, [A1 + A2 - 4]
            cmp     DV, E2
            jne     WordsDifferent32
            xor     DV, DV
            FUNCTION_RETURN
WordsDifferent32:
            bswap   DV
            bswap   E2
            cmp     DV, E2
            sbb     DV, DV
            or      DV, 1
            FUNCTION_RETURN
ELSE
WordStep:
            cmp     A2, 4
            jb      ByteStep
            xor     T1, T1
            mov     A3, A2
            sub     A3, 4
WordsLoop:
            mov     DV, [A0 + T1]
            mov     E2, [A1 + T1]
            cmp     DV, E2
            jne     WordsDifferent
            cmp     T1, A3
            je      WordsEqual
            add     T1, 4
            cmp     T1, A3
            jbe     WordsLoop
            mov     T1, A3
            jmp     WordsLoop
WordsEqual:
            xor     DV, DV
            FUNCTION_RETURN
WordsDifferent:
            bswap   DV
            bswap   E2
            cmp     DV, E2
            sbb     DV, DV
            or      DV, 1
            FUNCTION_RETURN
ENDIF
ByteStep:
            xor     T1, T1
BytesLoop:
            cmp     T1, A2
            jae     BytesEqual
            movzx   DV, BYTE PTR [A0 + T1]
            movzx   E2, BYTE PTR [A1 + T1]
            inc     T1
            cmp     DV, E2
            je      BytesLoop
            sbb     DV, DV
            or      DV, 1
            FUNCTION_RETURN
BytesEqual:
            xor     DV, DV
            FUNCTION_RETURN
Name ENDP
ENDM

COMPARE_WIDE MACRO Name:REQ
            LOCAL VectorStep, Found, Scalar, ScalarLoop, Different, Equal
FUNCTION_BEGIN Name, 3
            xor     T1, T1
VectorStep:
            mov     T2, A2
            sub     T2, T1
            cmp     T2, VW / 2
            jb      Scalar
            VLOADU  V0, [A0 + T1 * 2]
            VLOADU  V3, [A1 + T1 * 2]
            VCMPEQ  2, V0, V3
            VMASK   DV, V0
            xor     DV, MASKALL
            jnz     Found
            add     T1, VW / 2
            jmp     VectorStep
Found:
            bsf     DV, DV
            shr     DV, 1
            add     T1, RV
            jmp     ScalarLoop
Scalar:
ScalarLoop:
            cmp     T1, A2
            jae     Equal
            movzx   DV, WORD PTR [A0 + T1 * 2]
            movzx   E2, WORD PTR [A1 + T1 * 2]
            inc     T1
            cmp     DV, E2
            je      ScalarLoop
Different:
            sbb     DV, DV
            or      DV, 1
            VECTOR_RETURN
Equal:
            xor     DV, DV
            VECTOR_RETURN
Name ENDP
ENDM

FIND_PAIR MACRO Name:REQ, Unit:REQ
            LOCAL Again, Found, Found2, Scalar, ScalarLoop, ScalarNext, Done
FUNCTION_BEGIN Name, 4
            mov     T2, A3
    IF Unit EQ 2
            add     T2, T2
    ENDIF
            add     T2, A0
            mov     D3, D1
    IF Unit EQ 1
            and     D3, 0FFh
    ELSE
            and     D3, 0FFFFh
    ENDIF
            VBROADCAST Unit, V1, X1, D1
    IF Unit EQ 1
            shr     D1, 8
    ELSE
            shr     D1, 16
    ENDIF
            VBROADCAST Unit, V2, X2, D1
            xor     T1, T1
Again:
            mov     RV, A2
            sub     RV, T1
            cmp     RV, VW / Unit
            jb      Scalar
            VLOADU  V0, [A0 + T1 * Unit]
            VLOADU  V3, [T2 + T1 * Unit]
            VCMPEQ  Unit, V0, V1
            VCMPEQ  Unit, V3, V2
            VBINARY pand, V0, V3
            VMASK   DV, V0
            test    DV, DV
            jnz     Found
            add     T1, VW / Unit
            jmp     Again
Found:
            bsf     DV, DV
    IF Unit EQ 2
            shr     DV, 1
    ENDIF
            add     RV, T1
            VECTOR_RETURN
Scalar:
ScalarLoop:
            cmp     T1, A2
            jae     Done
    IF Unit EQ 1
            movzx   DV, BYTE PTR [A0 + T1]
            cmp     DV, D3
            jne     ScalarNext
            movzx   DV, BYTE PTR [T2 + T1]
            cmp     DV, D1
            je      Found2
    ELSE
            movzx   DV, WORD PTR [A0 + T1 * 2]
            cmp     DV, D3
            jne     ScalarNext
            movzx   DV, WORD PTR [T2 + T1 * 2]
            cmp     DV, D1
            je      Found2
    ENDIF
ScalarNext:
            inc     T1
            jmp     ScalarLoop
Done:
            mov     RV, A2
            VECTOR_RETURN
Found2:
            mov     RV, T1
            VECTOR_RETURN
Name ENDP
ENDM

FIND_ANY MACRO Name:REQ
            LOCAL HaveEnd, FirstAligned, Again, FoundAtCursor, FoundAtBase, Finish, NotFound, Done
FUNCTION_BEGIN Name, 3
            mov     RV, A2
            test    A2, A2
            jz      Done
            mov     T2, A2
            add     T2, A0
            jnc     HaveEnd
            mov     T2, -1
HaveEnd:
            VBROADCAST 1, V1, X1, D1
            shr     D1, 8
            VBROADCAST 1, V2, X2, D1
            shr     D1, 8
            VBROADCAST 1, V3, X3, D1
            mov     DV, D0
            and     DV, 0FFFh
            cmp     DV, 1000h - VW
            ja      FirstAligned
            VLOADU  V0, [A0]
            MATCH_ANY
            test    DV, DV
            jnz     FoundAtBase
            lea     T1, [A0 + VW]
            and     T1, -VW
            jmp     Again
FirstAligned:
            mov     T1, A0
            and     T1, -VW
            VLOADA  V0, [T1]
            MATCH_ANY
            mov     A3, A0
            and     D0, VW - 1
            shr     DV, cl
            mov     A0, A3
            test    DV, DV
            jnz     FoundAtBase
            add     T1, VW
Again:
            cmp     T1, T2
            jae     NotFound
            VLOADA  V0, [T1]
            MATCH_ANY
            test    DV, DV
            jnz     FoundAtCursor
            add     T1, VW
            jmp     Again
FoundAtCursor:
            bsf     DV, DV
            add     RV, T1
            sub     RV, A0
            jmp     Finish
FoundAtBase:
            bsf     DV, DV
Finish:
            sub     T2, A0
            cmp     RV, T2
            jae     NotFound
            VECTOR_RETURN
NotFound:
            mov     RV, A2
            VECTOR_RETURN
Done:
            FUNCTION_RETURN
Name ENDP
ENDM

MATCH_ANY MACRO
            VCOPY   V4, V0
            VCMPEQ  1, V4, V1
            VCOPY   V5, V0
            VCMPEQ  1, V5, V2
            VBINARY por, V4, V5
            VCMPEQ  1, V0, V3
            VBINARY por, V4, V0
            VMASK   DV, V4
ENDM

MOVE_BYTES MACRO Name:REQ
            LOCAL Above15, Above32, Above64, Move8, Move4, Move2, Done, LargeSize, SimpleLoop, LastFour, Aligned, AlignedLoop, NonTemporalLoop, AlignedTail, ForwardOverlap, ForwardLoop, ForwardRest, Backward, BackwardLoop, BackwardRest, VectorDone
FUNCTION_BEGIN Name, 3
            mov     RV, A0
            cmp     A2, 16
            jae     Above15
            cmp     A2, 8
            jae     Move8
            cmp     A2, 4
            jae     Move4
            cmp     A2, 1
            ja      Move2
            jb      Done
            mov     B2, BYTE PTR [A1]
            mov     BYTE PTR [A0], B2
            FUNCTION_RETURN
Move2:
            movzx   E1, WORD PTR [A1]
            movzx   E2, WORD PTR [A1 + A2 - 2]
            mov     WORD PTR [A0], W1
            mov     WORD PTR [A0 + A2 - 2], W2
            FUNCTION_RETURN
Move4:
            mov     E1, DWORD PTR [A1]
            mov     E2, DWORD PTR [A1 + A2 - 4]
            mov     DWORD PTR [A0], E1
            mov     DWORD PTR [A0 + A2 - 4], E2
            FUNCTION_RETURN
Move8:
IFDEF RAX
            mov     T1, QWORD PTR [A1]
            mov     T2, QWORD PTR [A1 + A2 - 8]
            mov     QWORD PTR [A0], T1
            mov     QWORD PTR [A0 + A2 - 8], T2
ELSE
            movq    xmm0, QWORD PTR [A1]
            movq    xmm1, QWORD PTR [A1 + A2 - 8]
            movq    QWORD PTR [A0], xmm0
            movq    QWORD PTR [A0 + A2 - 8], xmm1
ENDIF
Done:
            FUNCTION_RETURN
Above15:
            cmp     A2, 32
            ja      Above32
            movdqu  xmm0, XMMWORD PTR [A1]
            movdqu  xmm1, XMMWORD PTR [A1 + A2 - 16]
            movdqu  XMMWORD PTR [A0], xmm0
            movdqu  XMMWORD PTR [A0 + A2 - 16], xmm1
            FUNCTION_RETURN
Above32:
    IF VW EQ 32
            cmp     A2, 64
            ja      Above64
            vmovdqu ymm0, YMMWORD PTR [A1]
            vmovdqu ymm1, YMMWORD PTR [A1 + A2 - 32]
            vmovdqu YMMWORD PTR [A0], ymm0
            vmovdqu YMMWORD PTR [A0 + A2 - 32], ymm1
            VECTOR_RETURN
Above64:
            cmp     A2, 128
            ja      LargeSize
    ELSE
            cmp     A2, 64
            ja      LargeSize
    ENDIF
            VLOADU  V0, [A1]
            VLOADU  V1, [A1 + VW]
            VLOADU  V2, [A1 + A2 - VW * 2]
            VLOADU  V3, [A1 + A2 - VW]
            VSTOREU [A0], V0
            VSTOREU [A0 + VW], V1
            VSTOREU [A0 + A2 - VW * 2], V2
            VSTOREU [A0 + A2 - VW], V3
            VECTOR_RETURN
LargeSize:
            mov     T1, A0
            sub     T1, A1
            jz      Done
            cmp     T1, A2
            jb      Backward
            mov     T2, A1
            sub     T2, A0
            cmp     T2, A2
            jb      ForwardOverlap
            lea     A3, [A2 - VW * 4]
            cmp     A2, ALIGNED_COPY_THRESHOLD
            jae     Aligned
            xor     T1, T1
SimpleLoop:
            VLOADU  V0, [A1 + T1]
            VLOADU  V1, [A1 + T1 + VW]
            VLOADU  V2, [A1 + T1 + VW * 2]
            VLOADU  V3, [A1 + T1 + VW * 3]
            VSTOREU [A0 + T1], V0
            VSTOREU [A0 + T1 + VW], V1
            VSTOREU [A0 + T1 + VW * 2], V2
            VSTOREU [A0 + T1 + VW * 3], V3
            add     T1, VW * 4
            cmp     T1, A3
            jb      SimpleLoop
LastFour:
            VLOADU  V0, [A1 + A3]
            VLOADU  V1, [A1 + A3 + VW]
            VLOADU  V2, [A1 + A3 + VW * 2]
            VLOADU  V3, [A1 + A3 + VW * 3]
            VSTOREU [A0 + A3], V0
            VSTOREU [A0 + A3 + VW], V1
            VSTOREU [A0 + A3 + VW * 2], V2
            VSTOREU [A0 + A3 + VW * 3], V3
            VECTOR_RETURN
Aligned:
            VLOADU  V0, [A1]
            VSTOREU [A0], V0
            mov     T2, A1
            sub     T2, A0
            lea     T1, [A0 + VW]
            and     T1, -VW
            add     A3, A0
            cmp     A2, NONTEMPORAL_THRESHOLD
            jae     NonTemporalLoop
AlignedLoop:
            VLOADU  V0, [T1 + T2]
            VLOADU  V1, [T1 + T2 + VW]
            VLOADU  V2, [T1 + T2 + VW * 2]
            VLOADU  V3, [T1 + T2 + VW * 3]
            VSTOREA [T1], V0
            VSTOREA [T1 + VW], V1
            VSTOREA [T1 + VW * 2], V2
            VSTOREA [T1 + VW * 3], V3
            add     T1, VW * 4
            cmp     T1, A3
            jb      AlignedLoop
            jmp     AlignedTail
NonTemporalLoop:
            VLOADU  V0, [T1 + T2]
            VLOADU  V1, [T1 + T2 + VW]
            VLOADU  V2, [T1 + T2 + VW * 2]
            VLOADU  V3, [T1 + T2 + VW * 3]
            VSTORENT [T1], V0
            VSTORENT [T1 + VW], V1
            VSTORENT [T1 + VW * 2], V2
            VSTORENT [T1 + VW * 3], V3
            add     T1, VW * 4
            cmp     T1, A3
            jb      NonTemporalLoop
            sfence
AlignedTail:
            sub     A3, A0
            jmp     LastFour
ForwardOverlap:
            xor     T1, T1
ForwardLoop:
            lea     RV, [T1 + VW]
            cmp     RV, A2
            ja      ForwardRest
            VLOADU  V0, [A1 + T1]
            VSTOREU [A0 + T1], V0
            add     T1, VW
            jmp     ForwardLoop
ForwardRest:
            cmp     T1, A2
            jae     VectorDone
            movzx   DV, BYTE PTR [A1 + T1]
            mov     BYTE PTR [A0 + T1], al
            inc     T1
            jmp     ForwardRest
Backward:
            mov     T1, A2
BackwardLoop:
            cmp     T1, VW
            jb      BackwardRest
            sub     T1, VW
            VLOADU  V0, [A1 + T1]
            VSTOREU [A0 + T1], V0
            jmp     BackwardLoop
BackwardRest:
            test    T1, T1
            jz      VectorDone
            dec     T1
            movzx   DV, BYTE PTR [A1 + T1]
            mov     BYTE PTR [A0 + T1], al
            jmp     BackwardRest
VectorDone:
            mov     RV, A0
            VECTOR_RETURN
Name ENDP
ENDM

FILL_BYTES MACRO Name:REQ
            LOCAL Above15, Above32, Above64, Set8, Set4, Set2, Done, LargeSize, SimpleLoop, LastFour, Aligned, AlignedLoop, NonTemporalLoop
FUNCTION_BEGIN Name, 3
            mov     RV, A0
            movzx   E1, dl
            imul    E1, E1, 01010101h
            cmp     A2, 16
            jae     Above15
            cmp     A2, 8
            jae     Set8
            cmp     A2, 4
            jae     Set4
            cmp     A2, 1
            ja      Set2
            jb      Done
            mov     BYTE PTR [A0], dl
            FUNCTION_RETURN
Set2:
            mov     WORD PTR [A0], W1
            mov     WORD PTR [A0 + A2 - 2], W1
            FUNCTION_RETURN
Set4:
            mov     DWORD PTR [A0], E1
            mov     DWORD PTR [A0 + A2 - 4], E1
            FUNCTION_RETURN
Set8:
            movd    xmm0, E1
            pshufd  xmm0, xmm0, 0
            movq    QWORD PTR [A0], xmm0
            movq    QWORD PTR [A0 + A2 - 8], xmm0
Done:
            FUNCTION_RETURN
Above15:
            movd    xmm0, E1
            pshufd  xmm0, xmm0, 0
            cmp     A2, 32
            ja      Above32
            movdqu  XMMWORD PTR [A0], xmm0
            movdqu  XMMWORD PTR [A0 + A2 - 16], xmm0
            FUNCTION_RETURN
Above32:
    IF VW EQ 32
            vpbroadcastd ymm0, xmm0
            cmp     A2, 64
            ja      Above64
            vmovdqu YMMWORD PTR [A0], ymm0
            vmovdqu YMMWORD PTR [A0 + A2 - 32], ymm0
            VECTOR_RETURN
Above64:
            cmp     A2, 128
            ja      LargeSize
    ELSE
            cmp     A2, 64
            ja      LargeSize
    ENDIF
            VSTOREU [A0], V0
            VSTOREU [A0 + VW], V0
            VSTOREU [A0 + A2 - VW * 2], V0
            VSTOREU [A0 + A2 - VW], V0
            VECTOR_RETURN
LargeSize:
            lea     A3, [A2 - VW * 4]
            cmp     A2, ALIGNED_COPY_THRESHOLD
            jae     Aligned
            xor     T1, T1
SimpleLoop:
            VSTOREU [A0 + T1], V0
            VSTOREU [A0 + T1 + VW], V0
            VSTOREU [A0 + T1 + VW * 2], V0
            VSTOREU [A0 + T1 + VW * 3], V0
            add     T1, VW * 4
            cmp     T1, A3
            jb      SimpleLoop
LastFour:
            VSTOREU [A0 + A3], V0
            VSTOREU [A0 + A3 + VW], V0
            VSTOREU [A0 + A3 + VW * 2], V0
            VSTOREU [A0 + A3 + VW * 3], V0
            VECTOR_RETURN
Aligned:
            VSTOREU [A0], V0
            lea     T1, [A0 + VW]
            and     T1, -VW
            lea     T2, [A0 + A3]
            cmp     A2, NONTEMPORAL_THRESHOLD
            jae     NonTemporalLoop
AlignedLoop:
            VSTOREA [T1], V0
            VSTOREA [T1 + VW], V0
            VSTOREA [T1 + VW * 2], V0
            VSTOREA [T1 + VW * 3], V0
            add     T1, VW * 4
            cmp     T1, T2
            jb      AlignedLoop
            jmp     LastFour
NonTemporalLoop:
            VSTORENT [T1], V0
            VSTORENT [T1 + VW], V0
            VSTORENT [T1 + VW * 2], V0
            VSTORENT [T1 + VW * 3], V0
            add     T1, VW * 4
            cmp     T1, T2
            jb      NonTemporalLoop
            sfence
            jmp     LastFour
Name ENDP
ENDM

DISPATCH MACRO Name:REQ, Sse2Name:REQ, Avx2Name:REQ
            ALIGN   16
Name PROC
IFNDEF CRT_KERNEL_MODE
IFDEF RAX
            cmp     DWORD PTR [CrtSimdLevel], 2
ELSE
            cmp     DWORD PTR [_CrtSimdLevel], 2
ENDIF
            jae     Avx2Name
ENDIF
            jmp     Sse2Name
Name ENDP
ENDM

IFNDEF CRT_KERNEL_MODE
IFDEF RAX
EXTERN      CrtSimdLevel:DWORD
ELSE
EXTERN      _CrtSimdLevel:DWORD
ENDIF
ENDIF
