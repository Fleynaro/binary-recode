; Module purpose: provide a deterministic pair of branch sources that reach an
; unseeded executable target through unconditional and conditional jumps. With
; conditional jumps disabled, Ghidra rejects the shared destination before it
; evaluates the unconditional candidate's function-boundary state. The target
; lives in its own executable section so no preceding instruction can fall
; through into it.

OPTION CASEMAP:NONE
OPTION DOTNAME

EXTERN shared_return_conditional_gap_target:PROC

; Keep the unconditional candidate immediately before the fixture boundary's
; ordered code subsection so SharedReturnAnalysisCmd includes it in its scan.
.text$SharedReturnA SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_conditional_gap_source
shared_return_conditional_gap_source PROC FRAME
    .endprolog
    jmp shared_return_conditional_gap_target
shared_return_conditional_gap_source ENDP
.text$SharedReturnA ENDS

; This selected later function bounds the candidate scan interval above the gap source.
.text$SharedReturnB SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_conditional_gap_boundary
shared_return_conditional_gap_boundary PROC FRAME
    .endprolog
    ret
shared_return_conditional_gap_boundary ENDP
.text$SharedReturnB ENDS

; This independent conditional branch supplies an incoming conditional edge
; without placing its source in the contiguous candidate scan interval.
condbranch$A SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_conditional_branch_source
shared_return_conditional_branch_source PROC FRAME
    .endprolog
    test ecx, ecx
    jz shared_return_conditional_gap_target
    ret
shared_return_conditional_branch_source ENDP
condbranch$A ENDS

END
