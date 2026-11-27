; Module purpose: create a compact x64 PE where Ghidra's deferred provider-body repairs choose an owner by set
; iteration order. Two called functions reach one lower shared return block, and extra provider entries force the
; Java HashSet capacity high enough to make the higher-address candidate iterate first.

option casemap:none

.code

; The shared block precedes both candidate entries so Ghidra's first repair owns it unless a later repair order moves it.
PUBLIC repair_order_shared_return
repair_order_shared_return:
    ret

; Keeps both competing function entries live and gives each a non-jump reference before body repair begins.
PUBLIC repair_order_fixture_entry
repair_order_fixture_entry PROC FRAME
    .endprolog
    call repair_order_low_candidate
    call repair_order_high_candidate
    xor eax, eax
    ret
repair_order_fixture_entry ENDP

; A one-byte provider entry keeps the competing pair on distinct 16-byte Java hash buckets.
ALIGN 16
repair_order_padding PROC FRAME
    .endprolog
    ret
repair_order_padding ENDP

; This lower-address candidate shares a backward cold return with the higher entry below.
ALIGN 16
PUBLIC repair_order_low_candidate
repair_order_low_candidate PROC FRAME
    .endprolog
    test ecx, ecx
    jz NEAR PTR repair_order_shared_return
    ret
repair_order_low_candidate ENDP

; With the fixture's HashSet size, this higher candidate's address hashes to an earlier Java bucket.
ALIGN 16
PUBLIC repair_order_high_candidate
repair_order_high_candidate PROC FRAME
    .endprolog
    test ecx, ecx
    jz NEAR PTR repair_order_shared_return
    ret
repair_order_high_candidate ENDP

; These one-byte provider functions make the Ghidra redo/recreate sets exceed their 16-entry table threshold.
repair_order_fill_00 PROC FRAME
    .endprolog
    ret
repair_order_fill_00 ENDP
repair_order_fill_01 PROC FRAME
    .endprolog
    ret
repair_order_fill_01 ENDP
repair_order_fill_02 PROC FRAME
    .endprolog
    ret
repair_order_fill_02 ENDP
repair_order_fill_03 PROC FRAME
    .endprolog
    ret
repair_order_fill_03 ENDP
repair_order_fill_04 PROC FRAME
    .endprolog
    ret
repair_order_fill_04 ENDP
repair_order_fill_05 PROC FRAME
    .endprolog
    ret
repair_order_fill_05 ENDP
repair_order_fill_06 PROC FRAME
    .endprolog
    ret
repair_order_fill_06 ENDP
repair_order_fill_07 PROC FRAME
    .endprolog
    ret
repair_order_fill_07 ENDP
repair_order_fill_08 PROC FRAME
    .endprolog
    ret
repair_order_fill_08 ENDP
repair_order_fill_09 PROC FRAME
    .endprolog
    ret
repair_order_fill_09 ENDP
repair_order_fill_10 PROC FRAME
    .endprolog
    ret
repair_order_fill_10 ENDP

END
