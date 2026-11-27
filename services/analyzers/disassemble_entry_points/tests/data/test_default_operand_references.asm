; Small differential fixture for Ghidra CodeManager's default instruction references.
; It includes absolute memory operands outside the PE image and a branch whose target is its fall-through.

OPTION CASEMAP:NONE

PUBLIC fixture_entry

.code
fixture_entry PROC
    movsx ecx, BYTE PTR [1]
    movsx edx, BYTE PTR [0]
    mov DWORD PTR [0], 0
    jne SHORT fixture_fallthrough
fixture_fallthrough LABEL NEAR
    mov rax, QWORD PTR gs:[58h]
    prefetchw BYTE PTR [58h]
    prefetchw BYTE PTR [fixture_data]
    ret
fixture_entry ENDP

.data
ALIGN 8
fixture_data QWORD 0

END
