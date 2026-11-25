; File purpose: Supplies a link-only fallback main for MASM-only materialized builds when no recovered main exists.
; Keeping the fallback in MASM lets an ASM-only manifest build its executable without compiling an implicit C++ source.
OPTION CASEMAP:NONE
OPTION DOTNAME

.drectve SEGMENT INFO
    DB "/alternatename:main=recode_materialized_placeholder_main",0
.drectve ENDS

.code
PUBLIC recode_materialized_placeholder_main

; Returns success only when the recovered source set has no main; a recovered main remains the CRT's selected target.
recode_materialized_placeholder_main PROC
    xor eax, eax
    ret
recode_materialized_placeholder_main ENDP

END
