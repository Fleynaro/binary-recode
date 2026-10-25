; Reproduces a function whose indirect dispatch is decoded in a short body range while its switch cases are
; disjoint code blocks. One case contains a direct call so losing its target also loses a downstream function seed.

option casemap:none

EXTERN __ImageBase:BYTE

.code
PUBLIC switch_call_gap_entry

switch_call_gap_entry PROC
    cmp ecx, 7
    ja default_case
    mov eax, ecx
    lea r8, __ImageBase
    mov ecx, dword ptr [r8 + rax*4 + IMAGEREL switch_call_gap_table]
    add rcx, r8
    jmp rcx
switch_call_gap_entry ENDP

; These case blocks are intentionally not reachable by ordinary disassembly flow from the indirect dispatch.
; The switch table is their only entry evidence before Decompiler Switch Analysis runs.
case_0:
    mov eax, 10
    ret
case_1:
    mov eax, 20
    ret
case_2:
    mov eax, 30
    ret
case_3:
    mov eax, 40
    ret
case_4:
    sub rsp, 28h
    call switch_call_gap_target
    add rsp, 28h
    mov eax, 50
    ret
case_5:
    mov eax, 60
    ret
case_6:
    mov eax, 70
    ret
case_7:
    mov eax, 80
    ret
default_case:
    xor eax, eax
    ret

switch_call_gap_target PROC
    mov eax, 1
    ret
switch_call_gap_target ENDP

.const
ALIGN 4
switch_call_gap_table LABEL DWORD
    dd IMAGEREL case_0, IMAGEREL case_1, IMAGEREL case_2, IMAGEREL case_3
    dd IMAGEREL case_4, IMAGEREL case_5, IMAGEREL case_6, IMAGEREL case_7

END
