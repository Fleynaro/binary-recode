; Module purpose: provide unowned cold blocks beyond and inside provider rows plus unseeded nested-thunk destinations.
; The earlier return block lets tests compare which function retains a shared block after late placeholder repair.

option casemap:none

; The target's backward branch models a cold block ordered before its body in the primary code section.
EXTERN provider_thunk_flow_cold:PROC

text$zz SEGMENT ALIGN(16) 'CODE'
PUBLIC body_root_cold
body_root_cold:
    ; The block is intentionally reachable only from the explicit hot-code JMP.
    add eax, 7
    ret

; The second cold block keeps the tail-jump-after-.pdata case independent of
; body_root's in-row jump while remaining in the same executable subsection.
PUBLIC body_tail_cold
body_tail_cold:
    add eax, 9
    ret

; The source fixture jumps to this interior block; the owner's unwind row spans both its entry and its cold block.
PUBLIC provider_overlap_owner
provider_overlap_owner PROC FRAME
    .endprolog
    mov eax, edx
    jmp NEAR PTR provider_overlap_owner + 9
    db 0Fh, 0Bh
    add eax, 13
    ret
provider_overlap_owner ENDP

; This second pair shares a reachable block that lies after both runtime-function rows. It exercises function-body
; overlap reconciliation after normal flow traversal reaches a provider-row interior.
PUBLIC provider_shared_owner
provider_shared_owner PROC FRAME
    .endprolog
    mov eax, edx
    jmp NEAR PTR provider_shared_owner_cold
provider_shared_owner ENDP

PUBLIC provider_shared_owner_cold
provider_shared_owner_cold:
    add eax, 17
    ret

; Supplies an unseeded local thunk whose final return target also begins without a function placeholder.
PUBLIC provider_thunk_chain_middle
provider_thunk_chain_middle:
    jmp NEAR PTR provider_thunk_chain_final

PUBLIC provider_thunk_chain_final
provider_thunk_chain_final:
    ret

; Keeps the middle function thunk-shaped while its final target is an ordinary flow body rather than a RET stub.
PUBLIC provider_thunk_flow_middle
provider_thunk_flow_middle:
    jmp NEAR PTR provider_thunk_flow_target

; The stack adjustment makes this target an ordinary function; its direct JMP reaches a non-provider cold return block.
PUBLIC provider_thunk_flow_target
provider_thunk_flow_target:
    push rbx
    jmp NEAR PTR provider_thunk_flow_cold

text$zz ENDS

END
