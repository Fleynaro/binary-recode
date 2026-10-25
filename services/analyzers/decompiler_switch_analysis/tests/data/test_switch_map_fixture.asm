; Module purpose: This fixture isolates the GTA5-style two-level computed-jump table whose selector accepts 445 values
; and maps them to a write block, that block's internal continuation, or a default block. Its deliberately fragmented
; initial function body lets Ghidra and native recovery be compared on the same control-flow and RVA layout.

option casemap:none

EXTERN __ImageBase:BYTE

.code

; Keep the fixture code at offset 0xB0 so the PE rebasing helper can mirror GTA5's RVA 0x69A0B0.
db 0B0h dup (0)

PUBLIC fixture_entry

; Documents a small switch-shaped function for Ghidra/native analyzer comparison.
; Parameters: ECX is a selector in the inclusive range 0..444; RDX is an optional byte output pointer.
; Returns: AL is 0 for an out-of-range selector or 1 for either in-range table destination.
; Side effects: Writes the selected group marker through RDX when it is non-null.
; Invariants: The byte map contains 445 indices, each resolving through the three-entry relative-target table.
fixture_entry PROC
    test rdx, rdx
    je short selector_check
    mov byte ptr [rdx], 0
selector_check:
    cmp ecx, 1BCh
    ja short default_case
    lea r8, __ImageBase
    movsxd rax, ecx
    movzx eax, byte ptr [r8 + rax + 0105Ch]
    mov ecx, dword ptr [r8 + rax*4 + 01050h]
    add rcx, r8
    jmp rcx
fixture_entry ENDP

case_zero:
    test rdx, rdx
    je short case_zero_return
    mov byte ptr [rdx], 1
case_zero_return:
    mov al, 1
    ret

default_case:
    xor al, al
    ret

.code
ALIGN 16
target_table:
    dd IMAGEREL case_zero
    dd IMAGEREL case_zero_return
    dd IMAGEREL default_case

byte_map:
    db 00h, 00h, 00h, 02h, 00h, 02h, 02h, 02h, 02h, 01h, 01h, 02h, 02h, 02h, 00h, 02h
    db 00h, 02h, 00h, 00h, 00h, 02h, 00h, 00h, 02h, 00h, 00h, 02h, 02h, 02h, 02h, 00h
    db 00h, 02h, 02h, 02h, 02h, 02h, 00h, 02h, 02h, 02h, 02h, 02h, 00h, 02h, 00h, 00h
    db 02h, 00h, 00h, 00h, 02h, 02h, 02h, 02h, 00h, 00h, 02h, 02h, 02h, 02h, 02h, 00h
    db 02h, 02h, 02h, 00h, 01h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h
    db 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h
    db 00h, 00h, 02h, 02h, 00h, 00h, 00h, 00h, 00h, 01h, 00h, 02h, 02h, 02h, 02h, 02h
    db 02h, 02h, 02h, 02h, 02h, 02h, 00h, 00h, 00h, 02h, 02h, 02h, 00h, 02h, 00h, 02h
    db 00h, 02h, 00h, 02h, 02h, 00h, 00h, 00h, 02h, 00h, 02h, 02h, 02h, 02h, 02h, 02h
    db 01h, 02h, 02h, 02h, 01h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 01h, 02h, 02h, 02h
    db 00h, 02h, 00h, 02h, 02h, 00h, 02h, 02h, 02h, 00h, 02h, 02h, 02h, 02h, 02h, 02h
    db 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 00h, 00h, 02h, 02h, 02h, 02h, 00h, 02h
    db 02h, 02h, 02h, 02h, 02h, 02h, 02h, 00h, 00h, 00h, 02h, 00h, 02h, 02h, 00h, 02h
    db 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 00h, 00h, 00h, 02h, 00h, 02h, 02h
    db 00h, 00h, 02h, 02h, 02h, 02h, 00h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h
    db 00h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h
    db 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h
    db 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 00h, 00h
    db 00h, 00h, 00h, 02h, 02h, 00h, 02h, 00h, 00h, 00h, 00h, 00h, 00h, 02h, 02h, 02h
    db 00h, 02h, 02h, 00h, 02h, 00h, 02h, 02h, 02h, 02h, 00h, 00h, 00h, 02h, 02h, 00h
    db 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 00h, 02h, 01h, 02h, 02h, 02h, 00h, 00h
    db 00h, 00h, 02h, 02h, 02h, 00h, 00h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h, 02h
    db 02h, 02h, 02h, 02h, 00h, 00h, 02h, 00h, 02h, 02h, 02h, 02h, 02h, 00h, 02h, 02h
    db 02h, 02h, 02h, 02h, 02h, 00h, 02h, 02h, 02h, 00h, 02h, 02h, 02h, 02h, 00h, 02h
    db 02h, 02h, 02h, 02h, 00h, 02h, 00h, 00h, 00h, 00h, 00h, 00h, 00h, 00h, 00h, 00h
    db 00h, 02h, 00h, 00h, 00h, 00h, 02h, 00h, 02h, 02h, 02h, 02h, 02h, 02h, 00h, 00h
    db 00h, 01h, 02h, 02h, 02h, 00h, 00h, 02h, 00h, 02h, 02h, 02h, 02h, 02h, 02h, 00h
    db 02h, 02h, 00h, 02h, 02h, 02h, 02h, 02h, 02h, 00h, 02h, 00h, 00h

; Keep the decompiler's speculative 8-bit table walk inside mapped memory. GTA5's surrounding .text bytes let the
; native decompiler enumerate candidates beyond this 445-byte map before the analyzer filters them to the owner body.
byte_map_probe_padding:
    db 1000h dup (0)

END
