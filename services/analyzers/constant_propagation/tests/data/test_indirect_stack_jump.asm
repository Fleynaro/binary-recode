; Unowned x64 code stores a function pointer in a stack slot and transfers through it.
; This isolates constant-propagated indirect-jump references before Shared Return applies CALL_RETURN.

OPTION CASEMAP:NONE

PUBLIC fixture_entry
PUBLIC orphan_stack_jump
PUBLIC computed_jump_site
PUBLIC computed_target

.code
fixture_entry PROC
    ret
fixture_entry ENDP

; The harness disassembles this exported block but deliberately does not create a function for it.
orphan_stack_jump LABEL BYTE
    lea rax, computed_target
    mov qword ptr [rsp - 8], rax
computed_jump_site LABEL BYTE
    jmp qword ptr [rsp - 8]

computed_target PROC
    ret
computed_target ENDP

END
