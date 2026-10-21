; Module purpose: provide an indirect jump whose reference is deliberately added after an earlier SRA callback.
; The staged reference lets Java and native fixtures compare callback-time ReferenceManager visibility.

option casemap:none

latejumptext SEGMENT ALIGN(16) 'CODE'
PUBLIC shared_return_late_reference_source
shared_return_late_reference_source LABEL BYTE
    jmp rax
latejumptext ENDS

END
