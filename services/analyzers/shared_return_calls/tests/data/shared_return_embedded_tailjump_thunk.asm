; Mirrors the GTA5 overlap around D24 / CB5:
; - an ordinary CALL, NOP, JMP function tail-jumps backward to a thunk entry;
; - the thunk entry is decoded as part of a different function's body before it is a function;
; - the owner reaches both instructions before the tail-jump block has its own function entry.

OPTION CASEMAP:NONE

embedded_tail_a SEGMENT ALIGN(16) 'CODE'
shared_return_embedded_tail_thunk_target LABEL BYTE
    jmp NEAR PTR shared_return_embedded_tail_thunk_destination
embedded_tail_a ENDS

embedded_tail_b SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_embedded_tail_thunk_destination
shared_return_embedded_tail_thunk_destination PROC FRAME
    .endprolog
    ret
shared_return_embedded_tail_thunk_destination ENDP
embedded_tail_b ENDS

embedded_tail_c SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_embedded_tail_thunk_metric
shared_return_embedded_tail_thunk_metric PROC FRAME
    .endprolog
    ret
shared_return_embedded_tail_thunk_metric ENDP
embedded_tail_c ENDS

embedded_tail_d SEGMENT ALIGN(16) 'CODE'
shared_return_embedded_tail_thunk_source LABEL BYTE
    call NEAR PTR shared_return_embedded_tail_thunk_metric
    nop
    jmp NEAR PTR shared_return_embedded_tail_thunk_target
embedded_tail_d ENDS

embedded_tail_e SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_embedded_tail_thunk_caller
shared_return_embedded_tail_thunk_caller PROC FRAME
    .endprolog
    call NEAR PTR shared_return_embedded_tail_thunk_metric
    ret
shared_return_embedded_tail_thunk_caller ENDP
embedded_tail_e ENDS

embedded_tail_f SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_embedded_tail_thunk_owner
PUBLIC shared_return_embedded_tail_thunk_boundary

shared_return_embedded_tail_thunk_owner PROC FRAME
    .endprolog
    jz NEAR PTR shared_return_embedded_tail_thunk_source
    ret
shared_return_embedded_tail_thunk_owner ENDP

shared_return_embedded_tail_thunk_boundary PROC FRAME
    .endprolog
    ret
shared_return_embedded_tail_thunk_boundary ENDP
embedded_tail_f ENDS

END
