IFDEF RAX

        .code

CrtGuardCheckNop PROC
        ret
CrtGuardCheckNop ENDP

CrtGuardDispatchNop PROC
        jmp     rax
CrtGuardDispatchNop ENDP

ELSE

        .686P
        .model flat

        .code

_CrtGuardCheckNop PROC
        ret
_CrtGuardCheckNop ENDP

ENDIF

        END
