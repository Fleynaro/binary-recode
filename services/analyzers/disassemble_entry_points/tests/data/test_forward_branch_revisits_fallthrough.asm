; Makes a forward conditional target also occur on the linear fall-through path.
option casemap:none

.code

PUBLIC fixture_entry
fixture_entry PROC
    test rcx, rcx
    jz shared_return
    inc rax
shared_return:
    ret
fixture_entry ENDP

END
