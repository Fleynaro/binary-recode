; Module purpose: reproduce thunk-placeholder repair when the unresolved local target has a reachable body range
; below the wrapper entry, so Ghidra and native body carving can be compared around a backward shared-flow edge.

OPTION CASEMAP:NONE

thunk_placeholder_backward_repair SEGMENT ALIGN(16) 'CODE'
; This target-only RET sits below the wrapper and is reached by the later target's conditional branch.
shared_return_thunk_placeholder_backward_path LABEL BYTE
    ret
    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

PUBLIC shared_return_thunk_placeholder_backward_wrapper
shared_return_thunk_placeholder_backward_wrapper PROC FRAME
    .endprolog
    jmp NEAR PTR shared_return_thunk_placeholder_backward_target
shared_return_thunk_placeholder_backward_wrapper ENDP

    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

; The target remains an unseeded label until placeholder fix-up resolves the wrapper's tail jump.
shared_return_thunk_placeholder_backward_target LABEL BYTE
    jz NEAR PTR shared_return_thunk_placeholder_backward_path
    ret
thunk_placeholder_backward_repair ENDS

END
