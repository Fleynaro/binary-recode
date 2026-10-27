; Purpose: match Ghidra's stack propagation across a returning direct call.

OPTION CASEMAP:NONE

PUBLIC stack_probe_call_residual_candidate

_TEXT SEGMENT

stack_probe_call_residual_candidate PROC
    sub rsp, 40h
    call __security_check_cookie
    mov eax, dword ptr [rsp+20h]
    add rsp, 40h
    ret
stack_probe_call_residual_candidate ENDP

ALIGN 16
__security_check_cookie PROC
    ret
__security_check_cookie ENDP

_TEXT ENDS
END
