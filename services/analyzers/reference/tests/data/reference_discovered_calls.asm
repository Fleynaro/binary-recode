; Module purpose: This MASM fixture provides two prologue-free code locations so function-start heuristics cannot
; independently discover the hidden call site or its callee. The native and Ghidra analyzers must encounter the
; call only after Reference follows the address operand emitted by the C++ entry routine.

.code
PUBLIC reference_discovered_call_source
PUBLIC reference_discovered_call_target

; Emits a direct CALL followed by RET without a recognizable function prologue.
reference_discovered_call_source PROC
    call reference_discovered_call_target
    ret
reference_discovered_call_source ENDP

; Provides the smallest valid call destination while avoiding an independent start-pattern match.
reference_discovered_call_target PROC
    ret
reference_discovered_call_target ENDP

END
