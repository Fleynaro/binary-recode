; A back-edge block falls through into code committed by an earlier 2048-instruction set.
option casemap:none

.code

PUBLIC fixture_entry

fixture_entry PROC
    jmp short shared_target

back_edge:
    inc rax

shared_target:
    counter = 0
    REPT 2050
        db 048h, 083h, 0C0h, (counter AND 0FFh) ; add rax, imm8 with a varying byte
        counter = counter + 1
    ENDM
    test rcx, rcx
    jz back_edge
    ret
fixture_entry ENDP

END
