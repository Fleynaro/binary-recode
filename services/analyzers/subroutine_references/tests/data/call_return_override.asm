; Module purpose: Provide a minimal x64 PE with a direct JMP from an exported entry to an unowned code target.
; The Ghidra runner applies CALL_RETURN to that JMP before enabling only Subroutine References, proving the Java
; FunctionAnalyzer treats the overridden edge as a call and creates a function at the target.

option casemap:none

.code

PUBLIC call_return_override_source

call_return_override_source PROC
    jmp call_return_override_target
call_return_override_source ENDP

    db 0Eh dup (90h)

call_return_override_target:
    xor eax, eax
    ret

END
