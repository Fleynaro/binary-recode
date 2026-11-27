; Module purpose: reproduce body repair for a one-byte thunk placeholder whose decoded local target is created during
; repair, so Ghidra and native can be compared before Shared Return callbacks are involved.

OPTION CASEMAP:NONE

thunk_placeholder_repair SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_thunk_placeholder_wrapper
shared_return_thunk_placeholder_wrapper PROC
    jmp NEAR PTR shared_return_thunk_placeholder_target
shared_return_thunk_placeholder_wrapper ENDP

; The wrapper target is intentionally not exported or pre-defined as a function when placeholder repair begins.
    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

shared_return_thunk_placeholder_target LABEL BYTE
    jz NEAR PTR shared_return_thunk_placeholder_cold_path
    ret

; A second disjoint flow range makes the candidate body broad enough to expose repair-order differences.
    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

shared_return_thunk_placeholder_cold_path LABEL BYTE
    jmp NEAR PTR shared_return_thunk_placeholder_ultimate_target

    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

shared_return_thunk_placeholder_ultimate_target LABEL BYTE
    ret
thunk_placeholder_repair ENDS

END
