; Reproduces Ghidra's separation between instruction decoding order and InstructionSet commit order.
option casemap:none

.code

PUBLIC fixture_entry
fixture_entry PROC
    test rcx, rcx
    jz high_dispatch
    call intermediate_target
low_call:
    call discovered_target
    ret
high_dispatch:
    jmp high_call
high_call:
    call discovered_target
    ret
fixture_entry ENDP

PUBLIC intermediate_target
intermediate_target PROC
    ret
intermediate_target ENDP

PUBLIC discovered_target
discovered_target PROC
    int 3
    ret
discovered_target ENDP

END
