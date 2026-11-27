; This module provides deterministic terminal-jump and mapped-call candidates for Aggressive Instruction Finder.
; Both functions begin with the same two masked instructions as the C seed routines.

option casemap:none

EXTERN aggressive_sink:DWORD
EXTERN seed_00:PROC

.code

; Defines a weak candidate with a terminal jump to known code but no nonterminal information flow.
; The analyzer must still validate the jump target while excluding it from adds-information evidence.
aggressive_terminal_jump_candidate PROC
    mov eax, DWORD PTR [aggressive_sink]
    mov DWORD PTR [aggressive_sink], eax
    mov eax, DWORD PTR [aggressive_sink]
    mov DWORD PTR [aggressive_sink], eax
    jmp seed_00
aggressive_terminal_jump_candidate ENDP

ALIGN 16

; Provides a candidate whose repeated prefix is followed by a mapped nonterminal call.
; Five identical load semantics are separated by distinct immediate moves to distinguish global from consecutive guards.
; The stack reservation follows the hashed prefix so the C compiler cannot insert bytes before it.
; The function takes no arguments, restores its reserved shadow space, and returns normally.
aggressive_candidate PROC
    mov eax, DWORD PTR [aggressive_sink]
    mov DWORD PTR [aggressive_sink], eax
    mov eax, DWORD PTR [aggressive_sink]
    mov DWORD PTR [aggressive_sink], eax
    mov ecx, 1
    mov eax, DWORD PTR [aggressive_sink]
    mov ecx, 2
    mov eax, DWORD PTR [aggressive_sink]
    mov ecx, 3
    mov eax, DWORD PTR [aggressive_sink]
    mov ecx, 4
    mov eax, DWORD PTR [aggressive_sink]
    mov ecx, 5
    mov eax, DWORD PTR [aggressive_sink]
    sub rsp, 28h
    call seed_bad_callee
    add rsp, 28h
    ret
aggressive_candidate ENDP

; These exported seeds create a repeated two-instruction signature whose first eight bytes are all zero.
; Ghidra's PseudoDisassembler rejects that start before following its otherwise valid mapped call.
seed_zero_00 PROC
    db 8 dup (0)
    call seed_00
    ret
seed_zero_00 ENDP

seed_zero_01 PROC
    db 8 dup (0)
    call seed_00
    ret
seed_zero_01 ENDP

seed_zero_02 PROC
    db 8 dup (0)
    call seed_00
    ret
seed_zero_02 ENDP

seed_zero_03 PROC
    db 8 dup (0)
    call seed_00
    ret
seed_zero_03 ENDP

ALIGN 16

; Matches the zero-start seed signature but must be rejected by Ghidra's initial all-zero subroutine check.
aggressive_zero_candidate PROC
    db 8 dup (0)
    call seed_00
    ret
aggressive_zero_candidate ENDP

; Provides a valid mapped call target whose body must not be mistaken for candidate-owned pseudo-flow.
; Eight NOPs ensure Native's worklist encounters a repeated run even after it interleaves the caller's fallthrough.
seed_bad_callee PROC
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    ret
seed_bad_callee ENDP

ALIGN 16

; Provides a second independent candidate so one AIF invocation can prove bounded continuation batching preserves order.
aggressive_second_candidate PROC
    mov eax, DWORD PTR [aggressive_sink]
    mov DWORD PTR [aggressive_sink], eax
    mov eax, DWORD PTR [aggressive_sink]
    mov DWORD PTR [aggressive_sink], eax
    mov ecx, 1
    mov eax, DWORD PTR [aggressive_sink]
    mov ecx, 2
    mov eax, DWORD PTR [aggressive_sink]
    mov ecx, 3
    mov eax, DWORD PTR [aggressive_sink]
    mov ecx, 4
    mov eax, DWORD PTR [aggressive_sink]
    mov ecx, 5
    mov eax, DWORD PTR [aggressive_sink]
    sub rsp, 28h
    call seed_bad_callee
    add rsp, 28h
    ret
aggressive_second_candidate ENDP

; These starts deliberately leave the byte after the CALL undefined in Listing. Ghidra's AIF signature-frequency
; table hashes only the first instruction for such function entries, while candidate scanning still hashes the next
; instruction from memory. The matching undefined candidate must therefore not borrow this sparse start frequency.
ALIGN 16
aif_sparse_signature_seed_00 PROC
    call seed_00
    nop
    ret
aif_sparse_signature_seed_00 ENDP

aif_sparse_signature_seed_01 PROC
    call seed_00
    nop
    ret
aif_sparse_signature_seed_01 ENDP

aif_sparse_signature_seed_02 PROC
    call seed_00
    nop
    ret
aif_sparse_signature_seed_02 ENDP

aif_sparse_signature_seed_03 PROC
    call seed_00
    nop
    ret
aif_sparse_signature_seed_03 ENDP

aif_sparse_suffix_candidate PROC
    call seed_00
    nop
    ret
aif_sparse_suffix_candidate ENDP

END
