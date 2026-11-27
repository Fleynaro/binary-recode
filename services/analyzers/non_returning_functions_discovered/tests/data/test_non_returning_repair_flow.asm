; Module purpose: prototype Ghidra Ghidra-style repair of a PE provider entry reached only through a no-return call fall-through.
; Three callers provide post-call INT3 evidence for one target. A fourth caller resumes at an entry
; inside an overlapping provider body so ClearFlowAndRepairCmd can be checked for function removal.
option casemap:none
option dotname
.data
probe_global DWORD 0

.code
PUBLIC fixture_entry
fixture_entry PROC FRAME
    .endprolog
    call evidence_caller_one
    call evidence_caller_two
    call evidence_caller_three
    call victim_caller
    call chain_victim
    xor eax, eax
    ret
fixture_entry ENDP
PUBLIC noreturn_target
noreturn_target PROC FRAME
    .endprolog
    int 3
    ret
noreturn_target ENDP
evidence_caller_one PROC FRAME
    .endprolog
    mov DWORD PTR [probe_global], ecx
    call noreturn_target
    int 3
    ret
evidence_caller_one ENDP
evidence_caller_two PROC FRAME
    .endprolog
    mov DWORD PTR [probe_global], ecx
    call noreturn_target
    int 3
    ret
evidence_caller_two ENDP
evidence_caller_three PROC FRAME
    .endprolog
    mov DWORD PTR [probe_global], ecx
    call noreturn_target
    int 3
    ret
evidence_caller_three ENDP
PUBLIC victim_caller
victim_caller PROC FRAME
    .endprolog
    mov DWORD PTR [probe_global], ecx
    call noreturn_target
    nop
victim_provider_entry LABEL BYTE
    nop
    ret
victim_caller ENDP
PUBLIC chain_victim
chain_victim PROC FRAME
    .endprolog
    call noreturn_target
    mov eax, 7
    add eax, 9
    ret
chain_victim ENDP
.pdata SEGMENT READONLY 'DATA'
    DD imagerel victim_provider_entry
    DD imagerel victim_provider_end
    DD imagerel victim_provider_unwind
.pdata ENDS
.xdata SEGMENT READONLY 'DATA'
victim_provider_unwind LABEL BYTE
    DB 1, 0, 0, 0
.xdata ENDS
.code
victim_provider_end LABEL BYTE
END
