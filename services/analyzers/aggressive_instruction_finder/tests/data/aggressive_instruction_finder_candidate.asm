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
; The stack reservation follows the hashed prefix so the C compiler cannot insert bytes before it.
; The function takes no arguments, restores its reserved shadow space, and returns normally.
aggressive_candidate PROC
    mov eax, DWORD PTR [aggressive_sink]
    mov DWORD PTR [aggressive_sink], eax
    mov eax, DWORD PTR [aggressive_sink]
    mov DWORD PTR [aggressive_sink], eax
    sub rsp, 28h
    call seed_00
    add rsp, 28h
    ret
aggressive_candidate ENDP

END