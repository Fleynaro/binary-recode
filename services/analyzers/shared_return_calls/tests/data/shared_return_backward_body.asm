; Module purpose: provide a deterministic backward JMP from a later function into an earlier code block that the
; owner's multi-range body already contains. This reproduces the GTA5 case where Shared Return Calls may create a
; new entry inside another function's disjoint body range.

OPTION CASEMAP:NONE

; Separate code sections give the target no decoded predecessor, preventing the fallthrough guard from obscuring the
; target-ownership behavior under test. The linker orders the A section before the Z section.
backward_a SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_backward_body_target
shared_return_backward_body_target LABEL BYTE
    nop
    ret
backward_a ENDS

backward_z SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_backward_body_owner
shared_return_backward_body_owner PROC FRAME
    .endprolog
    mov eax, ecx
    jmp NEAR PTR shared_return_backward_body_target
shared_return_backward_body_owner ENDP
backward_z ENDS

END
