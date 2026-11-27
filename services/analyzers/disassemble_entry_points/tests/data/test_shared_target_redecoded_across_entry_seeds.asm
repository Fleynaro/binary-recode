; Two exported seeds reach one target through independent instruction-set passes.
option casemap:none

.code

PUBLIC fixture_branch_seed
PUBLIC fixture_fallthrough_seed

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
