; Module purpose: this minimal x64 PE checks that CALL's temporary return-address push does not leak into caller stack
; facts after return. A later indirect call reads the slot that would alias an old return address only if each prior
; CALL's p-code RSP decrement is incorrectly retained after control resumes at its fall-through instruction.

PUBLIC fixture_entry
PUBLIC computed_call_site
PUBLIC computed_target

.code
; Two ordinary calls establish return-address stores followed by an indirect read of the stale relative slot.
fixture_entry PROC
    sub rsp, 28h
    call helper_one
computed_target LABEL BYTE
    call helper_two
    nop
computed_call_site LABEL BYTE
    call qword ptr [rsp + 8]
    add rsp, 28h
    ret
fixture_entry ENDP

; Minimal targets ensure both preceding calls are valid direct calls with ordinary return flow.
helper_one PROC
    ret
helper_one ENDP

helper_two PROC
    ret
helper_two ENDP

END
