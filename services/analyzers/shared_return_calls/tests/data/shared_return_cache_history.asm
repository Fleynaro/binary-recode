; Module purpose: create an isolated instruction-order fixture for Shared Return Calls' cached function boundaries.
; An earlier unconditional back-jump has a conditional sibling target, a later forward jump advances the next boundary,
; and a final unconditional back-jump tests whether the earlier previous-function cache remains visible.

OPTION CASEMAP:NONE

cache_a SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_cache_previous
shared_return_cache_previous PROC
    ret
shared_return_cache_previous ENDP
cache_a ENDS

cache_b SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_cache_final_target
shared_return_cache_final_target LABEL BYTE
    nop
    ret

PUBLIC shared_return_cache_seed_target
shared_return_cache_seed_target LABEL BYTE
    nop
    ret
cache_b ENDS

cache_c SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_cache_conditional_source
shared_return_cache_conditional_source LABEL BYTE
    cmp eax, 0
    je NEAR PTR shared_return_cache_seed_target

PUBLIC shared_return_cache_seed_source
shared_return_cache_seed_source LABEL BYTE
    jmp NEAR PTR shared_return_cache_seed_target
cache_c ENDS

cache_z SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_cache_owner
shared_return_cache_owner PROC
    ret
shared_return_cache_owner ENDP

PUBLIC shared_return_cache_forward_source
shared_return_cache_forward_source LABEL BYTE
    jmp NEAR PTR shared_return_cache_terminal_target

PUBLIC shared_return_cache_later_source
shared_return_cache_later_source LABEL BYTE
    jmp NEAR PTR shared_return_cache_final_target

PUBLIC shared_return_cache_next
shared_return_cache_next PROC
    ret
shared_return_cache_next ENDP
cache_z ENDS

cache_zz SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_cache_terminal_target
shared_return_cache_terminal_target LABEL BYTE
    ret
cache_zz ENDS

END
