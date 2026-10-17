; Module purpose: define a standalone non-function code target for the Shared Return Calls conditional-edge fixture.
; Keeping this label in a separate executable section prevents an unrelated predecessor from falling through into
; the target, while omitting PROC and unwind metadata so only the analyzer can create its function.

OPTION CASEMAP:NONE
OPTION DOTNAME

condtarget$A SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_conditional_gap_target
shared_return_conditional_gap_target LABEL BYTE
    nop
    ret
condtarget$A ENDS

END
