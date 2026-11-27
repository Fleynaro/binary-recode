; Purpose: verify stack references through an XMM memory operand and a stack-derived GPR alias.

OPTION CASEMAP:NONE

PUBLIC stack_probe_vector_alias_candidate

_TEXT SEGMENT

stack_probe_vector_alias_candidate PROC
    sub rsp, 40h
    lea rcx, [rsp+20h]
    movups xmmword ptr [rcx-10h], xmm0
    ret
stack_probe_vector_alias_candidate ENDP

_TEXT ENDS
END
