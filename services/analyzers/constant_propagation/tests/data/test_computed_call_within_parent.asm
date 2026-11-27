; Module purpose: this minimal x64 PE creates a computed call into the body reached by its own fall-through path.
; It isolates whether constant-reference analysis materializes that call edge and whether Subroutine References
; splits an existing caller body when the newly discovered entry lies inside it.

PUBLIC fixture_entry
PUBLIC computed_call_site
PUBLIC computed_target

.code
; Supplies the PE entry point and a caller whose call destination is also a later instruction in its own flow body.
fixture_entry PROC
    lea rax, computed_target
computed_call_site LABEL BYTE
    call rax
    nop
computed_target LABEL BYTE
    ret
fixture_entry ENDP

END
