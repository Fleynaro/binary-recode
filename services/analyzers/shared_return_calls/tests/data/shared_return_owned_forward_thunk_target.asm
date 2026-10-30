; Module purpose: verify CreateFunctionCmd-style thunk creation can carve a forward-jump wrapper and create its
; decoded local target even when both instructions were already owned by an earlier function body.

OPTION CASEMAP:NONE

owned_forward_thunk SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_owned_forward_thunk_owner
shared_return_owned_forward_thunk_owner PROC
    mov eax, ecx

PUBLIC shared_return_owned_forward_thunk_wrapper
shared_return_owned_forward_thunk_wrapper LABEL BYTE
    jmp NEAR PTR shared_return_owned_forward_thunk_target
shared_return_owned_forward_thunk_owner ENDP

PUBLIC shared_return_owned_forward_thunk_target
shared_return_owned_forward_thunk_target PROC
    ret
shared_return_owned_forward_thunk_target ENDP

; This reverse ordering keeps the wrapper below the owner's entry while both paths reach the same forward target.
; CreateFunctionCmd must preserve the target in the later owner's body instead of promoting it to a thunk target.
PUBLIC shared_return_later_owner_thunk_wrapper
shared_return_later_owner_thunk_wrapper LABEL BYTE
    jmp NEAR PTR shared_return_later_owner_thunk_target

PUBLIC shared_return_later_owner_thunk_owner
shared_return_later_owner_thunk_owner PROC
    mov qword ptr [rsp + 8], rbx
    jmp NEAR PTR shared_return_later_owner_thunk_target
shared_return_later_owner_thunk_owner ENDP

PUBLIC shared_return_later_owner_thunk_target
shared_return_later_owner_thunk_target PROC
    ret
shared_return_later_owner_thunk_target ENDP
owned_forward_thunk ENDS

END
