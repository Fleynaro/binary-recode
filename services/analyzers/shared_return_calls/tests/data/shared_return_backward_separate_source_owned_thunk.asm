; Mirrors the GTA5 shape where a separate function tail-jumps backward into a thunk entry
; that another multi-range function currently owns.

OPTION CASEMAP:NONE

separate_owned_thunk_a SEGMENT ALIGN(16) 'CODE'
shared_return_separate_source_thunk_target LABEL BYTE
    jmp NEAR PTR shared_return_separate_source_thunk_destination
separate_owned_thunk_a ENDS

separate_owned_thunk_b SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_separate_source_thunk_destination
shared_return_separate_source_thunk_destination PROC FRAME
    .endprolog
    ret
shared_return_separate_source_thunk_destination ENDP
separate_owned_thunk_b ENDS

separate_owned_thunk_c SEGMENT ALIGN(16) 'CODE'
; Exporting the source makes it a known function before Shared Return Calls runs, matching the
; GTA5 case where this jump belongs to a separate ordinary function rather than the multi-range owner.
PUBLIC shared_return_separate_source_thunk_source
shared_return_separate_source_thunk_source LABEL BYTE
    push rbp
    lea rbp, [rsp]
    jmp NEAR PTR shared_return_separate_source_thunk_target
separate_owned_thunk_c ENDS

separate_owned_thunk_d SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_separate_source_thunk_caller
shared_return_separate_source_thunk_caller PROC FRAME
    .endprolog
    call NEAR PTR shared_return_separate_source_thunk_source
    ret
shared_return_separate_source_thunk_caller ENDP
separate_owned_thunk_d ENDS

separate_owned_thunk_z SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_separate_source_thunk_owner
PUBLIC shared_return_separate_source_thunk_boundary

shared_return_separate_source_thunk_owner PROC FRAME
    .endprolog
    jz NEAR PTR shared_return_separate_source_thunk_source
    jnz NEAR PTR shared_return_separate_source_thunk_target
    ret
shared_return_separate_source_thunk_owner ENDP

shared_return_separate_source_thunk_boundary PROC FRAME
    .endprolog
    ret
shared_return_separate_source_thunk_boundary ENDP
separate_owned_thunk_z ENDS

END
