FAST_FAIL_STACK_COOKIE_CHECK_FAILURE EQU 2

IFDEF RAX

        EXTERN  __security_cookie:QWORD

        .code

__security_check_cookie PROC
        cmp     rcx, __security_cookie
        jne     CookieMismatch
        ret

CookieMismatch:
        mov     ecx, FAST_FAIL_STACK_COOKIE_CHECK_FAILURE
        int     29h
__security_check_cookie ENDP

ELSE

        .686P
        .model flat

        EXTERN  ___security_cookie:DWORD

        .code

@__security_check_cookie@4 PROC
        cmp     ecx, ___security_cookie
        jne     CookieMismatch
        ret

CookieMismatch:
        mov     ecx, FAST_FAIL_STACK_COOKIE_CHECK_FAILURE
        int     29h
@__security_check_cookie@4 ENDP

ENDIF

        END
