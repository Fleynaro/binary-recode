; Module purpose: Defines a five-byte tail-jump source without compiler-generated prologue or x64 unwind metadata.
; Reference is the only configured analyzer that should decode this address from the mixed pointer table.

OPTION CASEMAP:NONE

EXTERN reference_shared_return_target:PROC
PUBLIC reference_shared_return_jump_source

.code

; Exposes the target return edge while intentionally leaving the source outside any seeded function body.
reference_shared_return_jump_source PROC
    jmp reference_shared_return_target
reference_shared_return_jump_source ENDP

END
