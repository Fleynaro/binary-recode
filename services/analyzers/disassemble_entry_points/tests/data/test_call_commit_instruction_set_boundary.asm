; Exercises reference commit order when Ghidra splits decoding at the 2048-instruction set limit.
option casemap:none

.code

PUBLIC fixture_entry
fixture_entry PROC
    test rcx, rcx
    jz high_call
    call discovered_target
    REPT 2050
    inc rax
    ENDM
    ret
high_call:
    call discovered_target
    ret
fixture_entry ENDP

PUBLIC discovered_target
discovered_target PROC
    int 3
    ret
discovered_target ENDP

END
