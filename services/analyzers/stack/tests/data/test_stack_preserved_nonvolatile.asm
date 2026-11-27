; Purpose: verify Windows x64 nonvolatile stack aliases survive ordinary calls.

OPTION CASEMAP:NONE

PUBLIC stack_probe_preserved_nonvolatile_candidate

_TEXT SEGMENT

stack_probe_preserved_nonvolatile_candidate PROC
    sub rsp, 40h
    lea rdi, [rsp+20h]
    lea rsi, [rsp+30h]
    call stack_probe_call_target
    lea rcx, [rdi-10h]
    mov dword ptr [rcx], edx
    lea rcx, [rsi-8h]
    mov dword ptr [rcx], edx
    ret
stack_probe_preserved_nonvolatile_candidate ENDP

ALIGN 16
stack_probe_call_target PROC
    ret
stack_probe_call_target ENDP

_TEXT ENDS
END
