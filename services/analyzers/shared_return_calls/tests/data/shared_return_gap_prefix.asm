; Module purpose: provide deterministic fallthrough and return blocks for the Shared Return Calls PE fixture. The
; final NOP in this ordered code subsection must fall through directly into the C++ target.

option casemap:none

EXTERN shared_return_gap_jump_thunk_target:PROC

gaptext$A SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_gap_fallthrough_prefix
shared_return_gap_fallthrough_prefix LABEL BYTE
    ; A full aligned contribution keeps the linker from inserting padding after the final NOP.
    REPT 16
    nop
    ENDM
gaptext$A ENDS

; A separate executable block has no predecessor code unit, so its single RET is a terminal but eligible jump target.
termtext SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_gap_terminal_target
shared_return_gap_terminal_target LABEL BYTE
    ret
termtext ENDS

; A known entry before the remote source makes its jump back to the thunk cross a function boundary.
jumpbefore SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_gap_jump_before_boundary
shared_return_gap_jump_before_boundary LABEL BYTE
    ret
jumpbefore ENDS

; Multiple local instructions prevent source creation from recognizing this site as a thunk itself.
jumpsource SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_gap_jump_source
shared_return_gap_jump_source LABEL BYTE
    mov eax, ecx
    add eax, 5
    jmp shared_return_gap_jump_thunk_target
jumpsource ENDS

; The selected following entry restores the preceding source body in Ghidra's ordered jump-scan set.
jumpafter SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_gap_jump_boundary
shared_return_gap_jump_boundary LABEL BYTE
    ret
jumpafter ENDS


END
