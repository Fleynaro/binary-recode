; Purpose: prove fallthrough-first symbolic stack state at a conditional join.

OPTION CASEMAP:NONE

PUBLIC stack_probe_branch_dynamic_offset_candidate

_TEXT SEGMENT

stack_probe_branch_dynamic_offset_candidate PROC
    sub rsp, 40h
    mov rax, 0ffffffffffffff0h
    test ecx, ecx
    jz short stack_branch_no_dynamic_adjustment
    sub rsp, rax
    jmp short stack_branch_join
stack_branch_no_dynamic_adjustment:
    nop
stack_branch_join:
    mov dword ptr [rsp+28h], edx
    ret
stack_probe_branch_dynamic_offset_candidate ENDP

_TEXT ENDS
END
