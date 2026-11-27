; Purpose: ensure stack facts follow control-flow paths instead of linear address order.

OPTION CASEMAP:NONE

PUBLIC stack_entry

_TEXT SEGMENT

stack_entry PROC
    sub rsp, 28h
    call stack_path_candidate
    call stack_loop_candidate
    call stack_same_size_overlap_candidate
    add rsp, 28h
    ret
stack_entry ENDP

ALIGN 16
stack_path_candidate PROC
    push rbp
    sub rsp, 20h
    lea rbp, [rsp+10h]
    test ecx, ecx
    jz stack_path_epilogue
    jmp stack_path_body

stack_path_epilogue:
    add rsp, 20h
    pop rbp
    ret

stack_path_body:
    mov dword ptr [rbp-4], ecx
    mov eax, dword ptr [rbp-4]
    add rsp, 20h
    pop rbp
    ret
stack_path_candidate ENDP

; A loop-carried register alias still refers to stack memory on the first iteration.
; Ghidra's symbolic stack analysis records each reached stack slot while following
; the loop, rather than dropping the address when the loop state widens.
ALIGN 16
stack_loop_candidate PROC
    sub rsp, 40h
    lea rax, [rsp+20h]
    mov ecx, 3
stack_loop_body:
    mov dword ptr [rax], ecx
    mov dword ptr [rax+4], ecx
    add rax, 8
    sub ecx, 1
    jnz stack_loop_body
    add rsp, 40h
    ret
stack_loop_candidate ENDP

; Ghidra leaves the original four-byte variable in place when a later access
; partially overlaps it by two bytes with the same access width. This fixture
; mirrors NewFunctionStackAnalysisCmd.accumulateVariable's equal-size early return.
ALIGN 16
stack_same_size_overlap_candidate PROC
    sub rsp, 28h
    mov dword ptr [rsp+10h], ecx
    mov dword ptr [rsp+0Eh], edx
    add rsp, 28h
    ret
stack_same_size_overlap_candidate ENDP

_TEXT ENDS
END
