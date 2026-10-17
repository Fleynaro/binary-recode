; Module purpose: provide a deterministic x64 PE fixture for Ghidra and native
; function-body boundary checks. It covers a jump into cold code beyond a
; provider range, a tail-jump beginning at that range's end, and a call-found
; wrapper with no unwind row whose six-byte memory store falls through into a tail jump.

option casemap:none

.data

; Gives the memory-store instruction a stable RIP-relative target like the GTA5 mismatch.
body_unwindless_global DWORD 0

.code

; Gives the PE a normal executable entry and reaches the body under test.
PUBLIC fixture_entry
fixture_entry PROC FRAME
    .endprolog
    call body_root
    call body_tail_root
    call body_unwindless_root
    xor eax, eax
    ret
fixture_entry ENDP

EXTERN body_root_cold:PROC
EXTERN body_tail_cold:PROC

; Emits a runtime-function row ending at the unconditional jump. Ghidra's
; FollowFlow should still include the directly reached block in another code
; subsection even though that target lies beyond the .pdata end address.
PUBLIC body_root
body_root PROC FRAME
    .endprolog
    mov eax, ecx
    jmp body_root_cold
body_root ENDP

; Models wrappers whose unwind row ends after the first instruction even
; though the next instruction is a reachable tail jump in the same code stream.
PUBLIC body_tail_root
body_tail_root PROC FRAME
    .endprolog
    mov eax, ecx
body_tail_root ENDP

; This label intentionally has no PROC or unwind row: its first instruction
; begins exactly at body_tail_root's provider end and must still be followed.
body_tail_root_jump:
    jmp body_tail_cold

; Represents a call-discovered wrapper with no runtime-function row at all.
; The memory write creates the same six-byte fall-through boundary seen in GTA5, so
; analysis must include the following tail jump when it creates the function later.
body_unwindless_root:
    mov dword ptr [body_unwindless_global], ecx
    jmp NEAR PTR body_root

END
