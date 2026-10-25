; Module purpose: Orders an unknown backward-JMP target, a known previous function, an unowned source in the gap,
; and a known next function in one deterministic executable section.

OPTION CASEMAP:NONE

PUBLIC reference_shared_return_boundary_target
PUBLIC reference_shared_return_boundary_previous
PUBLIC reference_shared_return_boundary_source
PUBLIC reference_shared_return_boundary_next

.code

; This target has no function metadata or common entry prologue and is the first instruction in the code section.
reference_shared_return_boundary_target PROC
    mov eax, 37h
    add eax, 0Bh
    ret
reference_shared_return_boundary_target ENDP

; Runtime-function metadata and an export establish the previous known boundary after the hidden target.
reference_shared_return_boundary_previous PROC FRAME
    sub rsp, 28h
    .allocstack 28h
    .endprolog
    add rsp, 28h
    ret
reference_shared_return_boundary_previous ENDP

; Reference discovers this source from the mixed table; its backward JMP crosses the previous function boundary.
reference_shared_return_boundary_source PROC
    jmp reference_shared_return_boundary_target
reference_shared_return_boundary_source ENDP

; Runtime-function metadata and the PE entry point establish the next known boundary after the hidden source.
reference_shared_return_boundary_next PROC FRAME
    sub rsp, 28h
    .allocstack 28h
    .endprolog
    add rsp, 28h
    ret
reference_shared_return_boundary_next ENDP

END
