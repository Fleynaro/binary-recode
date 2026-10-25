; Purpose: exercise stack-offset recovery when a function saves a non-frame register.
; The reserved shadow area keeps the x64 call ABI valid while local slots stay RSP-relative.

OPTION CASEMAP:NONE

EXTERN stack_worker:PROC
PUBLIC stack_rbx_worker

_TEXT SEGMENT

; Keep RBX live across a nested call and access locals below the saved register.
stack_rbx_worker PROC
    push rbx
    sub rsp, 30h
    mov ebx, ecx
    mov dword ptr [rsp+20h], ecx
    mov ecx, dword ptr [rsp+20h]
    call stack_worker
    mov dword ptr [rsp+28h], eax
    add eax, ebx
    add rsp, 30h
    pop rbx
    ret
stack_rbx_worker ENDP

_TEXT ENDS
END
