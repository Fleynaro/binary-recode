; Module purpose: reproduce the GTA5 body-range ordering where a lower candidate branches into a higher function's
; disjoint body range, allowing the native and Ghidra function-creation rules to be compared in isolation.

OPTION CASEMAP:NONE

forward_body_overlap SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_forward_body_candidate
shared_return_forward_body_candidate PROC
    jz NEAR PTR shared_return_forward_body_target
    ret
shared_return_forward_body_candidate ENDP

; Keep the owner non-thunk while its direct jump gives it a second, non-contiguous body range.
    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

PUBLIC shared_return_forward_body_owner
shared_return_forward_body_owner PROC
    mov eax, ecx
    jmp NEAR PTR shared_return_forward_body_target
shared_return_forward_body_owner ENDP

; The target lies above the owner's entry, matching the disputed GTA5 body-range direction.
    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

PUBLIC shared_return_forward_body_target
shared_return_forward_body_target PROC
    ret
shared_return_forward_body_target ENDP
forward_body_overlap ENDS

END
