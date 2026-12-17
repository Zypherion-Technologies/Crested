IFDEF RAX

        .code

__chkstk PROC
        lea     r10, [rsp + 8]
        xor     r11, r11
        sub     r10, rax
        cmovb   r10, r11

        mov     r11, rsp
        and     r11, -1000h

ProbePage:
        cmp     r11, r10
        jbe     Done
        sub     r11, 1000h
        test    byte ptr [r11], al
        jmp     ProbePage

Done:
        ret
__chkstk ENDP

ELSE

        .686P
        .model flat
        .code

__chkstk PROC
        push    ecx
        lea     ecx, [esp + 4]
        sub     ecx, eax
        sbb     eax, eax
        not     eax
        and     ecx, eax

        mov     eax, esp
        and     eax, -1000h

ProbeNext:
        cmp     ecx, eax
        jb      ProbePage

        mov     eax, ecx
        pop     ecx
        xchg    esp, eax
        mov     eax, [eax]
        mov     [esp], eax
        ret

ProbePage:
        sub     eax, 1000h
        test    [eax], eax
        jmp     ProbeNext
__chkstk ENDP

ENDIF

        END
