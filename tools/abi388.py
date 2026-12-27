"""Apply only to the disposable SDK build tree. Test the actual wrapper and helpers."""
from pathlib import Path
import sys

call = """    mov r12, rsp
    and rsp, -16
    call rax
    mov rsp, r12"""

def adapt(text):
    pre, body = text.split('.ncall:\n')
    body, post = body.split('    lock inc dword [NCDONE]')
    assert body.count('    call rax\n') == 1
    assert '    push r12' in post.split('save:\n')[1].split('restore:\n')[0]
    assert '    pop r12' in post.split('restore:\n')[1].split('notice:')[0]
    # Hoist the existing context base to fit the frame adjustment without
    # changing helper offsets. The callee preserves r12 under System V.
    body=body.replace('    lea rdi, [NCCTX]\n','')
    body=body.replace('    mov [NCCTX], rax','    lea rdi, [NCCTX]\n    mov [rdi], rax')
    body=body.replace('[NCCTX+8]', '[rdi+8]').replace('[NCCTX+0x18]', '[rdi+0x18]')
    body=body.replace('    call rax\n',call+'\n')
    return pre+'.ncall:\n'+body+'    lock inc dword [NCDONE]'+post

def fixture(text):
    helpers=text[text.index('\nsave:\n'):text.index('\nnotice:')]
    return """bits 64
default rel
section .text
global main
main:
    push r12
    push r13
    push r14
    mov r13, rsp
    mov r14d, 20000
.loop:
    test r14d, 1
    jz .ready
    sub rsp, 8
.ready:
    mov r12, rsp
    call save
    test r14d, 2
    jz .skip
    lea rax, [rel check_spill]
""" + call + """
    test eax, eax
    jnz .fail
.skip:
    call restore
    cmp r12, rsp
    jne .fail
    mov rsp, r13
    dec r14d
    jnz .loop
    xor eax, eax
    jmp .end
.fail:
    mov eax, 1
.end:
    mov rsp, r13
    pop r14
    pop r13
    pop r12
    ret
check_spill:
    push rbp
    mov rbp, rsp
    sub rsp, 32
    mov eax, 1
    test rbp, 15
    jnz .out
    pxor xmm0, xmm0
    movaps [rbp-32], xmm0
    xor eax, eax
.out:
    leave
    ret
""" + helpers

if __name__=='__main__':
    source=Path(sys.argv[1])
    modified=adapt(source.read_text())
    (Path(sys.argv[2])/'test388.asm').write_text(fixture(modified))
    source.write_text(modified)
