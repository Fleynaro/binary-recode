; Module purpose: this CRT-free x64 PE fixture distinguishes a raw PE RVA loaded through CALLIND from a VA.
; Three independent callers load the same 32-bit image-relative target from eight-byte cells and call indirectly.
; Ghidra keeps each caller's indirect target unresolved because CALLIND offsets are interpreted in the code space.

PUBLIC fixture_entry

.data
ALIGN 8
rva_slot_a DWORD IMAGEREL private_target
            DWORD 0
rva_slot_b DWORD IMAGEREL private_target
            DWORD 0
rva_slot_c DWORD IMAGEREL private_target
            DWORD 0

.code
; Provides the PE entry point and reaches all three caller routines through ordinary direct calls.
fixture_entry PROC
    call caller_a
    call caller_b
    call caller_c
    xor eax, eax
    ret
fixture_entry ENDP

; Models an indirect call whose memory cell contains an RVA rather than a relocated absolute pointer.
caller_a PROC
    call QWORD PTR [rva_slot_a]
    int 3
    xor eax, eax
    ret
caller_a ENDP

; Repeats the same target through an independent slot to supply threshold-level no-return evidence if rebased.
caller_b PROC
    call QWORD PTR [rva_slot_b]
    int 3
    xor eax, eax
    ret
caller_b ENDP

; Supplies a third independent indirect caller, matching the native discovery threshold of three call sites.
caller_c PROC
    call QWORD PTR [rva_slot_c]
    int 3
    xor eax, eax
    ret
caller_c ENDP

; This target must remain undiscovered because its only incoming values are raw, unrelocated RVAs.
private_target PROC
    xor eax, eax
    ret
private_target ENDP
END
