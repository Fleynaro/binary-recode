; Module purpose: Supplies ordered function boundaries, an unowned backward-jump destination, and two hidden jump sources.
; The exported known target gives one late-disassembled source an exact function destination; the second source targets
; ordinary code earlier in the same selected scan interval so only callback timing determines whether it is promoted.

OPTION CASEMAP:NONE

PUBLIC reference_late_shared_return_previous_boundary
PUBLIC reference_late_shared_return_candidate_target
PUBLIC reference_late_shared_return_known_target
PUBLIC reference_late_shared_return_known_source
PUBLIC reference_late_shared_return_gap_source
PUBLIC reference_late_shared_return_next_boundary

.code

; Provides the selected function's preceding boundary, keeping the candidate destination in the interval after it.
reference_late_shared_return_previous_boundary PROC
    mov eax, 1
    ret
reference_late_shared_return_previous_boundary ENDP

; Defines ordinary unowned code before the known target; it has no export, procedure record, or unwind metadata.
reference_late_shared_return_candidate_target:
    mov eax, 2Ah
    ret

; Provides the exact target function whose newly referenced entry selects the contiguous instruction scan.
reference_late_shared_return_known_target PROC
    mov eax, 37h
    ret
reference_late_shared_return_known_target ENDP

; Gives Reference one late source jump to the exact target function selected for Shared Return analysis.
reference_late_shared_return_known_source LABEL BYTE
    jmp reference_late_shared_return_known_target

; Gives the same discovered code region a backward jump to the unowned candidate destination.
reference_late_shared_return_gap_source LABEL BYTE
    jmp reference_late_shared_return_candidate_target

; Closes the scan interval after both hidden sources without making either source part of a known function body.
reference_late_shared_return_next_boundary PROC
    mov eax, 3
    ret
reference_late_shared_return_next_boundary ENDP

END
