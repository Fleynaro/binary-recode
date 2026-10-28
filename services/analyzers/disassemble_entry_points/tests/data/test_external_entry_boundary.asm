; Reproduces two adjacent exported entry points where the earlier body's
; fall-through reaches the later entry. Ghidra first selects both entries,
; then creates them as a batch; creating the earlier function carves the later
; entry out when its function is subsequently created.

OPTION CASEMAP:NONE

PUBLIC fixture_entry
PUBLIC preceding_entry
PUBLIC later_entry
PUBLIC branch_queue_entry
PUBLIC __security_check_cookie

.code
fixture_entry PROC
    ret
fixture_entry ENDP

preceding_entry LABEL BYTE
    nop
    nop
    nop

later_entry LABEL BYTE
    ret

; Two branches in the same linear instruction stream point to the same call target. Ghidra's
; DisassemblerQueue drains branch destinations in ascending address order after the current block,
; so the lower call site must be recorded before the higher call site even though its branch appears second.
branch_queue_entry PROC
    test ecx, ecx
    jz branch_queue_high
    test ecx, ecx
    jnz branch_queue_low
    ret
branch_queue_entry ENDP

ALIGN 16
branch_queue_low PROC
    call branch_queue_target
    ret
branch_queue_low ENDP

branch_queue_high PROC
    call branch_queue_target
    ret
branch_queue_high ENDP

branch_queue_target PROC
    int 3
branch_queue_target ENDP

; Keep a disconnected named export for verifying name seeding during function promotion.
__security_check_cookie PROC
    ret
__security_check_cookie ENDP

END
