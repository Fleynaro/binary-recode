; Reproduces a thunk whose referenced function reaches an unclaimed entry located
; between the thunk entry and its referenced function entry.

OPTION CASEMAP:NONE

thunk_interleaved_body SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_thunk_interleaved_wrapper
PUBLIC shared_return_thunk_interleaved_successor

shared_return_thunk_interleaved_wrapper PROC FRAME
    .endprolog
    jmp NEAR PTR shared_return_thunk_interleaved_target

; This branch target is inside the wrapper's provider range but part of the
; referenced function's reachable body.
shared_return_thunk_interleaved_secondary LABEL BYTE
    jmp NEAR PTR shared_return_thunk_interleaved_terminal
shared_return_thunk_interleaved_wrapper ENDP

    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

shared_return_thunk_interleaved_target LABEL BYTE
    jz NEAR PTR shared_return_thunk_interleaved_secondary
    ret

    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

shared_return_thunk_interleaved_terminal LABEL BYTE
    ret

; A later function tail-jumps back to the interleaved thunk. The following function's callback
; scans the preceding function body, matching SharedReturnAnalysisCmd.checkAboveFunction().
shared_return_thunk_interleaved_caller PROC FRAME
    .endprolog
    nop
    jmp NEAR PTR shared_return_thunk_interleaved_secondary
shared_return_thunk_interleaved_caller ENDP

shared_return_thunk_interleaved_successor PROC FRAME
    .endprolog
    ret
shared_return_thunk_interleaved_successor ENDP
thunk_interleaved_body ENDS

END
