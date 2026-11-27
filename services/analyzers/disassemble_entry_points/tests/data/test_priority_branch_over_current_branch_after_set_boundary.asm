; Reproduces Ghidra's priorityQueue beating a new currentBranchQueue flow after a 2048-instruction split.
option casemap:none

.code

PUBLIC fixture_entry
fixture_entry PROC
    REPT 2047
    inc rax
    ENDM
    jz previous_priority_target
    jnz current_set_target
    jmp analysis_done
current_set_target:
    ret
previous_priority_target:
    ret
analysis_done:
    ret
fixture_entry ENDP

END
