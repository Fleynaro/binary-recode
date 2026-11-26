; Two queued branch targets make one target instruction part of two uncommitted blocks.
option casemap:none

.code

PUBLIC fixture_entry

fixture_bootstrap PROC
    ret
fixture_bootstrap ENDP

fixture_entry PROC
    test rcx, rcx
    jz target_block
    test rdx, rdx
    jz shared_path
    ret
fixture_entry ENDP

shared_path:
    inc rax
target_block:
    ret

END
