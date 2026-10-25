; Purpose: exercise x64 PARAM recovery, same-start Reference string ownership, and a direct LEA after RDX changes.
; The final LEA case catches stale register constants overriding the address encoded by the LEA itself.
OPTION CASEMAP:NONE

PUBLIC fixture_entry
PUBLIC parameter_reference_consumer
PUBLIC parameter_reference_text
PUBLIC parameter_reference_text_interior_add
PUBLIC parameter_reference_partial_text
PUBLIC parameter_reference_partial_write
PUBLIC parameter_reference_call_partial_text
PUBLIC parameter_reference_call_partial_write
PUBLIC parameter_reference_branch_partial_text
PUBLIC parameter_reference_branch_partial_decoy
PUBLIC parameter_reference_branch_text_add
PUBLIC parameter_reference_branch_decoy_add
PUBLIC parameter_reference_branch_partial_write
PUBLIC parameter_reference_branch_no_call_text
PUBLIC parameter_reference_branch_no_call_decoy
PUBLIC parameter_reference_branch_no_call_text_add
PUBLIC parameter_reference_branch_no_call_decoy_add
PUBLIC parameter_reference_branch_no_call_write
PUBLIC parameter_reference_aligned_reference_text
PUBLIC parameter_reference_aligned_reference_lea
PUBLIC parameter_reference_branch_lea
PUBLIC parameter_reference_lea_overwrite_text
PUBLIC parameter_reference_lea_overwrite_decoy
PUBLIC parameter_reference_many_branch_entry
PUBLIC parameter_reference_many_branch_target_00
PUBLIC parameter_reference_many_branch_target_01
PUBLIC parameter_reference_many_branch_target_02
PUBLIC parameter_reference_many_branch_target_03
PUBLIC parameter_reference_many_branch_target_04
PUBLIC parameter_reference_many_branch_target_05
PUBLIC parameter_reference_many_branch_target_06
PUBLIC parameter_reference_many_branch_target_07
PUBLIC parameter_reference_many_branch_target_08
PUBLIC parameter_reference_many_branch_target_09
PUBLIC parameter_reference_many_branch_target_10
PUBLIC parameter_reference_many_branch_target_11
PUBLIC parameter_reference_many_branch_target_12
PUBLIC parameter_reference_many_branch_target_13
PUBLIC parameter_reference_many_branch_target_14
PUBLIC parameter_reference_many_branch_target_15
PUBLIC parameter_reference_many_branch_target_16
PUBLIC parameter_reference_many_branch_target_17
PUBLIC parameter_reference_many_branch_target_18
PUBLIC parameter_reference_many_branch_target_19

.const
ALIGN 4
parameter_reference_text BYTE "The quick brown fox jumps over the lazy dog.", 0
; PE sections start on a page boundary; place this fixture at section offset 0x100 so DL overwrites a zero byte.
.data
ORG 100h
parameter_reference_partial_text BYTE "The quick brown fox jumps over the lazy dog.", 0
ORG 200h
parameter_reference_call_partial_text BYTE "The quick brown fox jumps over the lazy dog.", 0
ORG 300h
parameter_reference_aligned_reference_text BYTE "PAUSE_MENU_SHARED_COMPONENTS_MP_01", 0
ORG 400h
parameter_reference_lea_overwrite_text BYTE "LEA_TARGET_SHORT", 0
parameter_reference_lea_overwrite_decoy BYTE "OLD_REGISTER_CONSTANT", 0
parameter_reference_many_branch_target_00 BYTE "branch_pointer_candidate_00", 0
parameter_reference_many_branch_target_01 BYTE "branch_pointer_candidate_01", 0
parameter_reference_many_branch_target_02 BYTE "branch_pointer_candidate_02", 0
parameter_reference_many_branch_target_03 BYTE "branch_pointer_candidate_03", 0
parameter_reference_many_branch_target_04 BYTE "branch_pointer_candidate_04", 0
parameter_reference_many_branch_target_05 BYTE "branch_pointer_candidate_05", 0
parameter_reference_many_branch_target_06 BYTE "branch_pointer_candidate_06", 0
parameter_reference_many_branch_target_07 BYTE "branch_pointer_candidate_07", 0
parameter_reference_many_branch_target_08 BYTE "branch_pointer_candidate_08", 0
parameter_reference_many_branch_target_09 BYTE "branch_pointer_candidate_09", 0
parameter_reference_many_branch_target_10 BYTE "branch_pointer_candidate_10", 0
parameter_reference_many_branch_target_11 BYTE "branch_pointer_candidate_11", 0
parameter_reference_many_branch_target_12 BYTE "branch_pointer_candidate_12", 0
parameter_reference_many_branch_target_13 BYTE "branch_pointer_candidate_13", 0
parameter_reference_many_branch_target_14 BYTE "branch_pointer_candidate_14", 0
parameter_reference_many_branch_target_15 BYTE "branch_pointer_candidate_15", 0
parameter_reference_many_branch_target_16 BYTE "branch_pointer_candidate_16", 0
parameter_reference_many_branch_target_17 BYTE "branch_pointer_candidate_17", 0
parameter_reference_many_branch_target_18 BYTE "branch_pointer_candidate_18", 0
parameter_reference_many_branch_target_19 BYTE "branch_pointer_candidate_19", 0
ORG 5E8h
parameter_reference_branch_partial_text BYTE "The quick brown fox jumps over the lazy dog.", 0
ORG 6E8h
parameter_reference_branch_partial_decoy BYTE "A different branch target with the same shape.", 0
ORG 8E8h
parameter_reference_branch_no_call_text BYTE "The quick brown fox jumps over the lazy dog.", 0
ORG 9E8h
parameter_reference_branch_no_call_decoy BYTE "A second branch target with the same shape.", 0

.code
fixture_entry PROC
    test ecx, ecx
    jz parameter_reference_branch_lea
    mov r8d, ebx
    jmp parameter_reference_branch_done
parameter_reference_branch_lea LABEL NEAR
    lea r8, parameter_reference_lea_overwrite_text
    jmp parameter_reference_branch_done
parameter_reference_branch_done LABEL NEAR
    lea rcx, parameter_reference_text
parameter_reference_text_interior_add LABEL NEAR
    add rcx, 1
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
    lea rdx, parameter_reference_partial_text
parameter_reference_partial_write LABEL NEAR
    mov dl, 1
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
    lea rdx, parameter_reference_call_partial_text
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
parameter_reference_call_partial_write LABEL NEAR
    mov dl, 1
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
    test ecx, ecx
    jz parameter_reference_branch_partial_decoy_path
    lea rdx, parameter_reference_branch_partial_text
parameter_reference_branch_text_add LABEL NEAR
    add rdx, 18h
    jmp parameter_reference_branch_partial_join
parameter_reference_branch_partial_decoy_path LABEL NEAR
    lea rdx, parameter_reference_branch_partial_decoy
parameter_reference_branch_decoy_add LABEL NEAR
    add rdx, 18h
parameter_reference_branch_partial_join LABEL NEAR
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
parameter_reference_branch_partial_write LABEL NEAR
    mov dl, 1
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
    test ecx, ecx
    jz parameter_reference_branch_no_call_decoy_path
    lea rdx, parameter_reference_branch_no_call_text
parameter_reference_branch_no_call_text_add LABEL NEAR
    add rdx, 18h
    jmp parameter_reference_branch_no_call_join
parameter_reference_branch_no_call_decoy_path LABEL NEAR
    lea rdx, parameter_reference_branch_no_call_decoy
parameter_reference_branch_no_call_decoy_add LABEL NEAR
    add rdx, 18h
parameter_reference_branch_no_call_join LABEL NEAR
parameter_reference_branch_no_call_write LABEL NEAR
    mov dl, 1
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
parameter_reference_aligned_reference_lea LABEL NEAR
    lea r8, parameter_reference_aligned_reference_text
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
    mov rdx, OFFSET parameter_reference_lea_overwrite_decoy
    lea rdx, parameter_reference_lea_overwrite_text
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
    call parameter_reference_many_branch_entry
    ret
fixture_entry ENDP

parameter_reference_consumer PROC
    ret
parameter_reference_consumer ENDP

; Twenty feasible pointer paths exceed the native reference-candidate bound and reveal any dropped PARAM edges.
parameter_reference_many_branch_entry PROC
    cmp ecx, 0
    je parameter_reference_many_branch_path_00
    cmp ecx, 1
    je parameter_reference_many_branch_path_01
    cmp ecx, 2
    je parameter_reference_many_branch_path_02
    cmp ecx, 3
    je parameter_reference_many_branch_path_03
    cmp ecx, 4
    je parameter_reference_many_branch_path_04
    cmp ecx, 5
    je parameter_reference_many_branch_path_05
    cmp ecx, 6
    je parameter_reference_many_branch_path_06
    cmp ecx, 7
    je parameter_reference_many_branch_path_07
    cmp ecx, 8
    je parameter_reference_many_branch_path_08
    cmp ecx, 9
    je parameter_reference_many_branch_path_09
    cmp ecx, 10
    je parameter_reference_many_branch_path_10
    cmp ecx, 11
    je parameter_reference_many_branch_path_11
    cmp ecx, 12
    je parameter_reference_many_branch_path_12
    cmp ecx, 13
    je parameter_reference_many_branch_path_13
    cmp ecx, 14
    je parameter_reference_many_branch_path_14
    cmp ecx, 15
    je parameter_reference_many_branch_path_15
    cmp ecx, 16
    je parameter_reference_many_branch_path_16
    cmp ecx, 17
    je parameter_reference_many_branch_path_17
    cmp ecx, 18
    je parameter_reference_many_branch_path_18
    lea rcx, parameter_reference_many_branch_target_19
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_00:
    lea rcx, parameter_reference_many_branch_target_00
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_01:
    lea rcx, parameter_reference_many_branch_target_01
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_02:
    lea rcx, parameter_reference_many_branch_target_02
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_03:
    lea rcx, parameter_reference_many_branch_target_03
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_04:
    lea rcx, parameter_reference_many_branch_target_04
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_05:
    lea rcx, parameter_reference_many_branch_target_05
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_06:
    lea rcx, parameter_reference_many_branch_target_06
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_07:
    lea rcx, parameter_reference_many_branch_target_07
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_08:
    lea rcx, parameter_reference_many_branch_target_08
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_09:
    lea rcx, parameter_reference_many_branch_target_09
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_10:
    lea rcx, parameter_reference_many_branch_target_10
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_11:
    lea rcx, parameter_reference_many_branch_target_11
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_12:
    lea rcx, parameter_reference_many_branch_target_12
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_13:
    lea rcx, parameter_reference_many_branch_target_13
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_14:
    lea rcx, parameter_reference_many_branch_target_14
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_15:
    lea rcx, parameter_reference_many_branch_target_15
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_16:
    lea rcx, parameter_reference_many_branch_target_16
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_17:
    lea rcx, parameter_reference_many_branch_target_17
    add rcx, 1
    jmp parameter_reference_many_branch_join
parameter_reference_many_branch_path_18:
    lea rcx, parameter_reference_many_branch_target_18
    add rcx, 1
parameter_reference_many_branch_join:
    sub rsp, 28h
    call parameter_reference_consumer
    add rsp, 28h
    ret
parameter_reference_many_branch_entry ENDP

END
