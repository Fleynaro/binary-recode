; Keep the PE entry point disjoint from two placeholder exports so both exports enter one Ghidra doDisassembly batch.
option casemap:none

.code

PUBLIC fixture_entry
PUBLIC fixture_branch_seed
PUBLIC fixture_fallthrough_seed

fixture_entry PROC
    ret
fixture_entry ENDP

fixture_branch_seed PROC
    test rcx, rcx
    jz shared_target
    ret
fixture_branch_seed ENDP

fixture_fallthrough_seed PROC
    inc rax
fixture_fallthrough_seed ENDP

shared_target:
    ret

END
