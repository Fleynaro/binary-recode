; Module purpose: Provides an undecorated tail jump and a small return body with no .pdata function records.
; This keeps the jump destination absent from initial function-start and provider-function seeds.

OPTION CASEMAP:NONE

PUBLIC reference_shared_return_gap_source
PUBLIC reference_shared_return_gap_target

.code

; Reference reaches this source only through the mixed pointer table, not from the PE entry's flow graph.
reference_shared_return_gap_source PROC
    jmp reference_shared_return_gap_target
reference_shared_return_gap_source ENDP

; Starts with ordinary arithmetic rather than a recognizable x64 prologue or a terminal flow instruction.
reference_shared_return_gap_target PROC
    mov eax, 37h
    add eax, 0Bh
    ret
reference_shared_return_gap_target ENDP

END
