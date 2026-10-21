; Module purpose: provide the code-added jump event used to test Ghidra's SharedReturnJumpAnalyzer callback path.
; The branch targets an existing boundary; the callback then scans that boundary's adjacent range for a separate
; unseeded Shared Return candidate.

option casemap:none

EXTERN shared_return_gap_jump_boundary:PROC

triggertext SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_instruction_trigger
shared_return_instruction_trigger LABEL BYTE
    jmp shared_return_gap_jump_boundary
triggertext ENDS

END