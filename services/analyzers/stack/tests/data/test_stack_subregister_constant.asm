; Purpose: verify x64 zero-extension from R9D is visible through the later R9 alias.

OPTION CASEMAP:NONE

PUBLIC stack_probe_subregister_stack_alias_candidate

_TEXT SEGMENT

stack_probe_subregister_stack_alias_candidate PROC
    sub rsp, 100h
    mov edx, 4
    lea r9d, [rdx+7Ch]
    lea rcx, [rsp+20h]
    add rcx, r9
    movups xmmword ptr [rcx-10h], xmm0
    ret
stack_probe_subregister_stack_alias_candidate ENDP

_TEXT ENDS
END
