; Regression fixture for call edges inside code made unreachable by a discovered no-return call.
option casemap:none
.data
probe_global DWORD 0

.code
PUBLIC fixture_entry
fixture_entry PROC
    call evidence_caller_one
    call evidence_caller_two
    call evidence_caller_three
    call call_edge_victim
    xor eax, eax
    ret
fixture_entry ENDP

PUBLIC noreturn_target
noreturn_target PROC
    int 3
    ret
noreturn_target ENDP

evidence_caller_one PROC
    mov DWORD PTR [probe_global], ecx
    call noreturn_target
    int 3
    ret
evidence_caller_one ENDP

evidence_caller_two PROC
    mov DWORD PTR [probe_global], ecx
    call noreturn_target
    int 3
    ret
evidence_caller_two ENDP

evidence_caller_three PROC
    mov DWORD PTR [probe_global], ecx
    call noreturn_target
    int 3
    ret
evidence_caller_three ENDP

PUBLIC call_edge_victim
call_edge_victim PROC
    call noreturn_target
    call repair_only_callee
    mov eax, 7
    add eax, 9
    ret
call_edge_victim ENDP

repair_only_callee PROC
    mov eax, 42
    ret
repair_only_callee ENDP
END
