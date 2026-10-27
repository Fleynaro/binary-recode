; Reproduces a backward Shared Return candidate that is already part of another function body.
; The candidate is a one-instruction thunk to an exported destination function, with no conditional flow to it.

OPTION CASEMAP:NONE

owned_thunk_a SEGMENT ALIGN(16) 'CODE'
shared_return_owned_thunk_entry LABEL BYTE
    jmp NEAR PTR shared_return_owned_thunk_destination
owned_thunk_a ENDS

owned_thunk_b SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_owned_thunk_destination
shared_return_owned_thunk_destination PROC FRAME
    .endprolog
    ret
shared_return_owned_thunk_destination ENDP
owned_thunk_b ENDS

owned_thunk_z SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_owned_thunk_owner
PUBLIC shared_return_owned_thunk_boundary

shared_return_owned_thunk_owner PROC FRAME
    .endprolog
    jz NEAR PTR shared_return_owned_thunk_destination
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    jmp NEAR PTR shared_return_owned_thunk_entry
shared_return_owned_thunk_owner ENDP

shared_return_owned_thunk_boundary PROC FRAME
    .endprolog
    ret
shared_return_owned_thunk_boundary ENDP
owned_thunk_z ENDS

END
