; Purpose: exercise stack-offset recovery when a function saves a non-frame register.
; The reserved shadow area keeps the x64 call ABI valid while local slots stay RSP-relative.

OPTION CASEMAP:NONE

EXTERN stack_worker:PROC
PUBLIC stack_rbx_worker
PUBLIC stack_parameter_candidate
PUBLIC __chkstk

_TEXT SEGMENT

; Keep RBX live across a nested call and access locals below the saved register.
stack_rbx_worker PROC
    push rbx
    sub rsp, 30h
    mov ebx, ecx
    mov dword ptr [rsp+20h], ecx
    mov ecx, dword ptr [rsp+20h]
    call stack_parameter_candidate
    call stack_worker
    mov dword ptr [rsp+28h], eax
    call stack_overlap_worker
    mov eax, dword ptr [rsp+28h]
    add eax, ebx
    add rsp, 30h
    pop rbx
    ret
stack_rbx_worker ENDP

; Two accesses overlap by three bytes. Ghidra combines them into one stack variable.
stack_overlap_worker PROC
    sub rsp, 28h
    mov byte ptr [rsp+20h], cl
    mov dword ptr [rsp+1Fh], ecx
    mov eax, dword ptr [rsp+1Fh]
    lea rdx, [rsp+10h]
    lea r10, [rsp+8]
    mov dword ptr [r10], ecx
    add rsp, 28h
    ret
stack_overlap_worker ENDP

; The first Windows x64 stack argument starts at RSP+28h at function entry.
; With stack-parameter creation disabled this remains a stack reference, but it
; must not become a local variable.
stack_parameter_candidate PROC
    mov rax, qword ptr [rsp+28h]
    call stack_probe_candidate
    call stack_probe_chkstk_candidate
    call stack_probe_large_chkstk_candidate
    ret
stack_parameter_candidate ENDP

; Exercise a stack allocation whose size is held in a general-purpose register.
stack_probe_candidate PROC
    mov eax, 100h
    sub rsp, rax
    mov dword ptr [rsp+8], ecx
    add rsp, rax
    ret
stack_probe_candidate ENDP

; Ghidra's alloca_probe call-fixup models __chkstk as a stack-neutral call and
; preserves RAX, which still carries the dynamic allocation size afterwards.
stack_probe_chkstk_candidate PROC
    mov eax, 100h
    call __chkstk
    sub rsp, rax
    mov dword ptr [rsp+8], ecx
    add rsp, rax
    ret
stack_probe_chkstk_candidate ENDP

; Cover the same chkstk path with a page-sized frame and saved registers, as
; used by the CRT text-conversion routines in the integration fixture.
stack_probe_large_chkstk_candidate PROC
    mov qword ptr [rsp+8], rbx
    mov qword ptr [rsp+18h], rbp
    push rsi
    push rdi
    push r14
    mov eax, 1450h
    call __chkstk
    sub rsp, rax
    mov byte ptr [rsp+41h], 1
    add rsp, rax
    pop r14
    pop rdi
    pop rsi
    call stack_probe_dynamic_alias_join_candidate
    ret
stack_probe_large_chkstk_candidate ENDP

; Make a stack-relative register alias disagree across two control-flow paths
; before the same memory store. This mirrors the large text-conversion loops
; where a pointer into a dynamic frame advances on only one predecessor.
stack_probe_dynamic_alias_join_candidate PROC
    mov eax, 1450h
    call __chkstk
    sub rsp, rax
    lea rbx, [rsp+40h]
    test ecx, ecx
    je short stack_probe_dynamic_alias_join_store
    inc rbx
stack_probe_dynamic_alias_join_store:
    mov byte ptr [rbx], 2
    add rsp, rax
    call stack_probe_rcx_chkstk_candidate
    ret
stack_probe_dynamic_alias_join_candidate ENDP

; The exported symbol lets both PE analysis pipelines attach the x64 compiler
; specification's alloca_probe call-fixup to this direct call target.
__chkstk PROC
    ret
__chkstk ENDP

; The fallthrough path materializes -16 in RCX while the alternate path leaves it unknown.
; Ghidra follows fallthrough first, then its alloca_probe fix-up preserves RCX across the call.
stack_probe_rcx_chkstk_candidate PROC
    push rbp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 60h
    lea rbp, [rsp+50h]
    mov r8, -10h
    test ecx, ecx
    jne short stack_probe_rcx_chkstk_ready
    mov rcx, r8
stack_probe_rcx_chkstk_ready:
    and rcx, -10h
    mov rax, rcx
    call __chkstk
    sub rsp, rcx
    lea rbx, [rsp+50h]
    mov dword ptr [rbx], ecx
    add rsp, rcx
    add rsp, 60h
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    ret
stack_probe_rcx_chkstk_candidate ENDP

_TEXT ENDS
END
