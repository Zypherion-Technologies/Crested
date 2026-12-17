INCLUDE Simd.inc

            .code

IFDEF RAX

CrtReadCpuIdentification PROC FRAME
            push    rbx
            .pushreg rbx
            .endprolog
            mov     eax, ecx
            mov     ecx, edx
            cpuid
            mov     [r8], eax
            mov     [r8 + 4], ebx
            mov     [r8 + 8], ecx
            mov     [r8 + 12], edx
            pop     rbx
            ret
CrtReadCpuIdentification ENDP

CrtReadExtendedControlRegister PROC
            xgetbv
            shl     rdx, 32
            or      rax, rdx
            ret
CrtReadExtendedControlRegister ENDP

ELSE

_CrtReadCpuIdentification PROC
            push    ebx
            push    esi
            mov     eax, [esp + 12]
            mov     ecx, [esp + 16]
            mov     esi, [esp + 20]
            cpuid
            mov     [esi], eax
            mov     [esi + 4], ebx
            mov     [esi + 8], ecx
            mov     [esi + 12], edx
            pop     esi
            pop     ebx
            ret
_CrtReadCpuIdentification ENDP

_CrtReadExtendedControlRegister PROC
            mov     ecx, [esp + 4]
            xgetbv
            ret
_CrtReadExtendedControlRegister ENDP

ENDIF

            END
