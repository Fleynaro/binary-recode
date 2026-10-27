; Module purpose: provide a deterministic x64 PE fixture for Ghidra and native
; function-body boundary checks. It covers jumps beyond provider ranges,
; call-found wrappers without unwind rows, overlap ownership, and nested thunk
; repair including a thunk target initially claimed by a later provider body.

option casemap:none

.data

; Gives the memory-store instruction a stable RIP-relative target like the GTA5 mismatch.
body_unwindless_global DWORD 0
body_thunk_clear_global DWORD 0FFFFFFFFh

.code

; Gives the PE a normal executable entry and reaches the body under test.
PUBLIC fixture_entry
fixture_entry PROC FRAME
    .endprolog
    call body_root
    call body_tail_root
    call body_unwindless_root
    call provider_owned_wrapper
    xor eax, eax
    ret
fixture_entry ENDP

; Ghidra follows direct flow into initialized non-executable memory by default. This exported caller isolates that
; behavior from the executable-only entry-seed filter by calling the one-byte RET below.
PUBLIC body_nonexec_caller
body_nonexec_caller PROC
    call NEAR PTR body_nonexec_callee
    ret
body_nonexec_caller ENDP

EXTERN body_root_cold:PROC
EXTERN body_tail_cold:PROC
EXTERN provider_overlap_owner:PROC
EXTERN provider_shared_owner_cold:PROC
EXTERN provider_thunk_chain_middle:PROC
EXTERN provider_thunk_flow_middle:PROC
EXTERN __imp_GetCurrentProcess:QWORD
EXTERN __imp_ExitProcess:QWORD

; A runtime-function row includes an INT3 immediately after a no-return imported call. The byte analyzer stops at the
; call, while the pre-existing provider body retains that final Listing instruction in the Ghidra oracle.
PUBLIC body_known_noreturn_provider_tail
body_known_noreturn_provider_tail PROC FRAME
    .endprolog
    xor ecx, ecx
    call QWORD PTR [__imp_ExitProcess]
    int 3
body_known_noreturn_provider_tail ENDP

; Emits a runtime-function row ending at the unconditional jump. Ghidra's
; FollowFlow should still include the directly reached block in another code
; subsection even though that target lies beyond the .pdata end address.
PUBLIC body_root
body_root PROC FRAME
    .endprolog
    mov eax, ecx
    jmp body_root_cold
body_root ENDP

; Models wrappers whose unwind row ends after the first instruction even
; though the next instruction is a reachable tail jump in the same code stream.
PUBLIC body_tail_root
body_tail_root PROC FRAME
    .endprolog
    mov eax, ecx
body_tail_root ENDP

; This label intentionally has no PROC or unwind row: its first instruction
; begins exactly at body_tail_root's provider end and must still be followed.
body_tail_root_jump:
    jmp body_tail_cold

; Represents a call-discovered wrapper with no runtime-function row at all.
; The memory write creates the same six-byte fall-through boundary seen in GTA5, so
; analysis must include the following tail jump when it creates the function later.
body_unwindless_root:
    mov dword ptr [body_unwindless_global], ecx
    jmp NEAR PTR body_root

; The wrapper is discovered from the call above. Its target is initially part of a later provider body; Ghidra's
; CreateFunctionCmd releases that target from the owner's body before resolving the wrapper as a thunk.
provider_owned_wrapper:
    jmp NEAR PTR provider_owned_target

provider_owned_target:
    ret

; This provider starts after the target and reaches it as a conditional cold block. The row makes the owner exist
; before Subroutine References asks the wrapper to create the thunk target.
PUBLIC provider_later_owner
provider_later_owner PROC FRAME
    .endprolog
    test ecx, ecx
    jz NEAR PTR provider_owned_target
    xor eax, eax
    ret
provider_later_owner ENDP

; Exercises two provider rows whose control-flow ranges overlap without sharing an entry point. The source branch lands
; inside the owner's row, after an unreachable byte gap, so the owner must retain the cold block during body repair.
PUBLIC provider_overlap_source
provider_overlap_source PROC FRAME
    .endprolog
    mov eax, ecx
    jmp NEAR PTR provider_overlap_owner + 9
provider_overlap_source ENDP

; Reaches the same out-of-row cold block as a later provider-backed function. Ghidra's body fix-up gives that shared
; block to the later function entry after overlap carving, even though both flow walks can decode it.
PUBLIC provider_shared_source
provider_shared_source PROC FRAME
    .endprolog
    mov eax, ecx
    jmp NEAR PTR provider_shared_owner_cold
provider_shared_source ENDP

; Reproduces a provider placeholder that points to an undiscovered thunk, which then points to a new local target.
; Body repair must create the target first without treating the nested thunk's own entry as a cycle back to its caller.
PUBLIC provider_thunk_chain_root
provider_thunk_chain_root PROC FRAME
    .endprolog
    jmp NEAR PTR provider_thunk_chain_middle
provider_thunk_chain_root ENDP

; Adds a longer thunk chain whose final ordinary function tail-jumps to an unseeded cold return block. This separates
; thunk identity from target-body flow so placeholder repair ordering can be compared with Ghidra on a small PE.
PUBLIC provider_thunk_flow_root
provider_thunk_flow_root PROC FRAME
    .endprolog
    jmp NEAR PTR provider_thunk_flow_middle
provider_thunk_flow_root ENDP

; Keep the shared cold RET adjacent to the provider thunk-flow root so the overlap-order test's expected range is not
; split by the independent thunk-recognition fixtures below.
PUBLIC provider_thunk_flow_cold
provider_thunk_flow_cold:
    ret

; Models Ghidra's accepted 8-bit register side effect in thunk wrappers. The byte result is not consumed before the
; direct tail jump, so CreateThunkFunctionCmd classifies this entry as a thunk even though the MOV writes DL.
PUBLIC body_byte_register_thunk
body_byte_register_thunk PROC
    mov dl, 1
    jmp NEAR PTR body_root
body_byte_register_thunk ENDP

; Writing byte-sized flags is allowed only when the wrapper's transfer calculation uses known inputs. ECX is an
; unknown entry value here, so Ghidra must keep the comparison-and-jump sequence as an ordinary function.
PUBLIC body_compare_register_wrapper
body_compare_register_wrapper PROC
    cmp ecx, 5fh
    jmp NEAR PTR body_root
body_compare_register_wrapper ENDP

; Ghidra permits arithmetic p-code that writes RAM before a direct tail jump; the input is fully known and no
; register state is changed, so this remains a thunk despite the two in-place data clears.
PUBLIC body_memory_arithmetic_thunk
body_memory_arithmetic_thunk PROC
    and DWORD PTR [body_thunk_clear_global], 0
    jmp NEAR PTR body_root
body_memory_arithmetic_thunk ENDP

; The PE import table resolves this indirect transfer to an external function. It must be represented as a thunk,
; while an indirect jump through an ordinary local data slot remains an unresolved non-thunk case below.
PUBLIC body_import_thunk
body_import_thunk PROC
    jmp QWORD PTR [__imp_GetCurrentProcess]
body_import_thunk ENDP

; This wrapper writes an unused 64-bit register before the same imported indirect jump. Ghidra resolves the IAT
; destination but rejects thunk classification because RCX remains an unconsumed visible side effect.
PUBLIC body_import_jump_with_register_side_effect
body_import_jump_with_register_side_effect PROC
    mov rcx, QWORD PTR [body_unwindless_global]
    jmp QWORD PTR [__imp_GetCurrentProcess]
body_import_jump_with_register_side_effect ENDP

; Exercises Ghidra's eight-byte local-branch rule: the tail JMP lands on a local RET, so the preceding byte-register
; write and short jump are ordinary function flow rather than a thunk transfer.
PUBLIC body_near_local_branch_wrapper
body_near_local_branch_wrapper PROC
    mov dl, 1
    jmp SHORT body_near_local_branch_return
body_near_local_branch_return:
    ret
body_near_local_branch_wrapper ENDP

; The call target begins one byte before an exported function entry. Decoding there forms a five-byte MOV that
; overlaps the later owner, while Ghidra keeps a one-byte function body at the call target with no instruction.
body_overlap_candidate:
    DB 048h
PUBLIC body_overlap_owner
body_overlap_owner PROC
    DB 089h, 054h, 024h, 010h
    xor eax, eax
    ret
body_overlap_owner ENDP

; A separate caller reaches the one-byte overlap case without shifting the instruction offsets used by other fixtures.
PUBLIC body_overlap_candidate_caller
body_overlap_candidate_caller PROC
    call body_overlap_candidate
    ret
body_overlap_candidate_caller ENDP

; This memory-indirect jump names a data slot, not a concrete code destination. Its entry must remain creatable when
; the slot cannot be resolved to a flow target by the selected analyzers.
PUBLIC body_indirect_data_jump_wrapper
body_indirect_data_jump_wrapper PROC
    jmp QWORD PTR [body_indirect_target_slot]
body_indirect_data_jump_wrapper ENDP

.data
; Store a local code pointer in non-executable memory so the fixture can distinguish a pointer slot from a branch
; destination without requiring imports or a separate analysis stage.
body_indirect_target_slot QWORD OFFSET body_root
; This valid RET byte is a direct CALL destination in initialized, non-executable .data memory.
body_nonexec_callee BYTE 0C3h

END
