; Assertions execute the same 8086 routines used by the editor.
CHECKB MACRO operand, value
    LOCAL good
    cmp BYTE PTR operand, value
    je good
    jmp TestFail
good:
ENDM

CHECKW MACRO operand, value
    LOCAL good
    cmp WORD PTR operand, value
    je good
    jmp TestFail
good:
ENDM

CHECK_OK MACRO
    LOCAL good
    jnc good
    jmp TestFail
good:
ENDM

CHECK_ERROR MACRO
    LOCAL good
    jc good
    jmp TestFail
good:
ENDM
