OPTION CASEMAP:NONE

.code

; These functions have identical, call-free bodies but unrelated names. Their
; exact FID match is long enough to exceed the 14.6 search floor but short
; enough to stay below the 30-point multiple-name markup threshold.
fid_ambiguous_alpha PROC
    mov eax, ecx
    xor eax, 11223344h
    add eax, 55667788h
    rol eax, 3
    sub eax, 13579BDFh
    xor eax, 2468ACE0h
    rol eax, 5
    add eax, 1020304h
    xor eax, 76543210h
    rol eax, 7
    add eax, 12345678h
    xor eax, 0A5A5A5A5h
    sub eax, 31415926h
    rol eax, 9
    xor eax, 55AA55AAh
    ret
fid_ambiguous_alpha ENDP

fid_ambiguous_beta PROC
    mov eax, ecx
    xor eax, 11223344h
    add eax, 55667788h
    rol eax, 3
    sub eax, 13579BDFh
    xor eax, 2468ACE0h
    rol eax, 5
    add eax, 1020304h
    xor eax, 76543210h
    rol eax, 7
    add eax, 12345678h
    xor eax, 0A5A5A5A5h
    sub eax, 31415926h
    rol eax, 9
    xor eax, 55AA55AAh
    ret
fid_ambiguous_beta ENDP

END
