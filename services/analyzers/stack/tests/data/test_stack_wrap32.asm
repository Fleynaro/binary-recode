; Purpose: verify Ghidra's stack-offset narrowing after a 64-bit dynamic allocation wraps.

OPTION CASEMAP:NONE

PUBLIC stack_probe_wrapped_stack_offset_candidate

_TEXT SEGMENT

stack_probe_wrapped_stack_offset_candidate PROC
    sub rsp, 40h
    mov rax, 0ffffffffffffff0h
    call __chkstk
    sub rsp, rax
    lea rbx, [rsp+50h]
    mov dword ptr [rbx], 1
    mov dword ptr [rsp+28h], ecx
    add rsp, rax
    add rsp, 40h
    ret
stack_probe_wrapped_stack_offset_candidate ENDP

ALIGN 16
__chkstk PROC
    ret
__chkstk ENDP

_TEXT ENDS
END
