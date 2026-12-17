#include "Crt/Security/StackProbe.h"

#if defined( CRT_ABI_MSVC ) && defined( CRT_ARCH_X64 ) && !defined( CRT_MASM )

CRT_NAKED
VOID
__chkstk(
    VOID
    )
{
    __asm__( "leaq 8(%rsp), %r10\n\t"
             "xorl %r11d, %r11d\n\t"
             "subq %rax, %r10\n\t"
             "cmovbq %r11, %r10\n\t"
             "movq %rsp, %r11\n\t"
             "andq $-4096, %r11\n"
             "1:\n\t"
             "cmpq %r10, %r11\n\t"
             "jbe 2f\n\t"
             "subq $4096, %r11\n\t"
             "testb %al, (%r11)\n\t"
             "jmp 1b\n"
             "2:\n\t"
             "retq\n\t" );
}

#endif

#if defined( CRT_ABI_GNU )

CRT_NAKED
VOID
___chkstk_ms(
    VOID
    )
{
    __asm__( "pushq %rcx\n\t"
             "pushq %rax\n\t"
             "cmpq $0x1000, %rax\n\t"
             "leaq 24(%rsp), %rcx\n\t"
             "jb 2f\n"
             "1:\n\t"
             "subq $0x1000, %rcx\n\t"
             "orq $0, (%rcx)\n\t"
             "subq $0x1000, %rax\n\t"
             "cmpq $0x1000, %rax\n\t"
             "ja 1b\n"
             "2:\n\t"
             "subq %rax, %rcx\n\t"
             "orq $0, (%rcx)\n\t"
             "popq %rax\n\t"
             "popq %rcx\n\t"
             "retq\n\t" );
}

#endif
