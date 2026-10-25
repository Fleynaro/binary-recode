; Minimal order-controlled fixture: the JMP source is code in the address gap, not a function body.

option casemap:none

orphan_gap$A SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_orphan_gap_previous
shared_return_orphan_gap_previous LABEL BYTE
    ret
orphan_gap$A ENDS

orphan_gap$B SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_orphan_gap_source
shared_return_orphan_gap_source LABEL BYTE
    jmp NEAR PTR shared_return_orphan_gap_target
orphan_gap$B ENDS

orphan_gap$C SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_orphan_gap_boundary
shared_return_orphan_gap_boundary LABEL BYTE
    ret
orphan_gap$C ENDS

orphan_gap$D SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_orphan_gap_target
shared_return_orphan_gap_target LABEL BYTE
    mov eax, ecx
    add eax, 7
    ret
orphan_gap$D ENDS

END
