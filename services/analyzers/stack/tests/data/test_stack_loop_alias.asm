; Purpose: isolate loop-carried pointer tracking for Ghidra's Stack analyzer.

OPTION CASEMAP:NONE

PUBLIC stack_probe_loop_carried_alias_candidate

_TEXT SEGMENT

stack_probe_loop_carried_alias_candidate PROC
    sub rsp, 40h
    lea rdx, [rsp+20h]
    mov ecx, 2
stack_probe_loop_carried_alias_loop:
    test ecx, ecx
    je short stack_probe_loop_carried_alias_access
    add rdx, 2
    dec ecx
    jmp short stack_probe_loop_carried_alias_loop
stack_probe_loop_carried_alias_access:
    mov al, byte ptr [rdx]
    add rsp, 40h
    ret
stack_probe_loop_carried_alias_candidate ENDP

_TEXT ENDS
END
