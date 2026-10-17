; Module purpose: place the branch destination in a separate executable COFF
; subsection without a PROC or unwind row, isolating the PE provider-boundary
; behavior that the matching hot-code fixture tests.

option casemap:none

text$zz SEGMENT ALIGN(16) 'CODE'
PUBLIC body_root_cold
body_root_cold:
    ; The block is intentionally reachable only from the explicit hot-code JMP.
    add eax, 7
    ret

; The second cold block keeps the tail-jump-after-.pdata case independent of
; body_root's in-row jump while remaining in the same executable subsection.
PUBLIC body_tail_cold
body_tail_cold:
    add eax, 9
    ret
text$zz ENDS

END
