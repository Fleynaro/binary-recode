; Fixture purpose: make Shared Return's function-event batching observable.
; The new boundary's single-range body owns the later backward-jump source. A successor callback can re-add that body
; to the union scan set even though the boundary's own callback deletes it.

OPTION CASEMAP:NONE

callback_scope SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_callback_previous
shared_return_callback_previous PROC
    ret
shared_return_callback_previous ENDP

PUBLIC shared_return_callback_first_boundary
shared_return_callback_first_boundary PROC
    ret
shared_return_callback_first_boundary ENDP

; The first selected-function callback scans this gap and discovers the later boundary.
PUBLIC shared_return_callback_first_jump
shared_return_callback_first_jump LABEL BYTE
    jmp NEAR PTR shared_return_callback_new_boundary

PUBLIC shared_return_callback_owner
shared_return_callback_owner PROC
    jz NEAR PTR shared_return_callback_owned_target
shared_return_callback_owner ENDP

; Keep the owner's destination in a truly disjoint body range instead of adjacent to its conditional branch.
    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

; This ordinary instruction belongs to the owner body but is not itself a function entry.
PUBLIC shared_return_callback_owned_target
shared_return_callback_owned_target LABEL BYTE
    nop

; Trap bytes keep the target boundary independent from its preceding owner body.
    db 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh, 0CCh

PUBLIC shared_return_callback_new_boundary
shared_return_callback_new_boundary LABEL BYTE
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop

; This jump is inside the new function body and points back into the owner's disjoint body range.
PUBLIC shared_return_callback_late_jump
shared_return_callback_late_jump LABEL BYTE
    jmp NEAR PTR shared_return_callback_owned_target

; Defining this later code callback selects the function after the new boundary.
PUBLIC shared_return_callback_instruction_trigger
shared_return_callback_instruction_trigger LABEL BYTE
    jmp NEAR PTR shared_return_callback_next_boundary

PUBLIC shared_return_callback_next_boundary
shared_return_callback_next_boundary PROC
    ret
shared_return_callback_next_boundary ENDP
callback_scope ENDS

END
