; Purpose: test Ghidra's selected stack reference for a repeated loop access.

OPTION CASEMAP:NONE

PUBLIC stack_probe_loop_repeated_reference_candidate

_TEXT SEGMENT

stack_probe_loop_repeated_reference_candidate PROC
    sub rsp, 40h
    lea rdx, [rsp+20h]
    mov ecx, 2
stack_probe_loop_repeated_reference_loop:
    test byte ptr [rdx], 1
    jz short stack_probe_loop_repeated_reference_access
    nop
stack_probe_loop_repeated_reference_access:
    test byte ptr [rdx], 2
    jz short stack_probe_loop_repeated_reference_continue
    or byte ptr [rdx], 2
stack_probe_loop_repeated_reference_continue:
    add rdx, 2
    dec ecx
    jnz short stack_probe_loop_repeated_reference_loop
    add rsp, 40h
    ret
stack_probe_loop_repeated_reference_candidate ENDP

_TEXT ENDS
END
