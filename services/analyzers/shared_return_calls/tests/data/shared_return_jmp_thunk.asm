; Module purpose: define an unseeded one-instruction executable thunk for the Shared Return Calls Java parity case.
; Keeping the target in a separate object lets MASM emit the cross-section relocation that the linker resolves.

option casemap:none

EXTERN shared_return_target:PROC

jumptext SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_gap_jump_thunk_target
shared_return_gap_jump_thunk_target LABEL BYTE
    jmp shared_return_target
jumptext ENDS

END
