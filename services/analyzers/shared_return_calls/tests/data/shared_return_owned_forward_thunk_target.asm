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

; An outer function-flow walk reaches a forward thunk whose target is backward from that thunk. Ghidra first carves
; the complete outer body out of this owner, then resolves the nested thunk chain. This catches early recursion that
; tries to create the inner target before the outer body has released it.
PUBLIC shared_return_nested_thunk_owner
shared_return_nested_thunk_owner PROC
    mov eax, ecx

PUBLIC shared_return_nested_thunk_outer
shared_return_nested_thunk_outer LABEL BYTE
    jmp NEAR PTR shared_return_nested_thunk_inner

PUBLIC shared_return_nested_thunk_target
shared_return_nested_thunk_target LABEL BYTE
    ret

PUBLIC shared_return_nested_thunk_inner
shared_return_nested_thunk_inner LABEL BYTE
    jmp NEAR PTR shared_return_nested_thunk_target
shared_return_nested_thunk_owner ENDP
owned_forward_thunk ENDS

END
