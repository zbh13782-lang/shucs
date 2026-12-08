.8086
.model small
.stack 1000h
include CHECK.INC
.data
include STATE.INC
testCase db 0
okText db 'FILE TESTS OK',13,10,'$'
failText db 'FILE FAIL case: $'
badMagic db 'BADMAG.PIX',0
shortFile db 'SHORT.PIX',0
shortHead db 'HEAD.PIX',0
badColor db 'BADCOL.PIX',0
extraFile db 'EXTRA.PIX',0
missingFile db 'NOFILE.PIX',0
badDirectory db 'NO_DIR\ART.PIX',0
.code
include CORE.INC
include FILES.INC
include SAVES.INC
main proc
    mov ax,@data
    mov ds,ax
    mov es,ax
    cld
    call InitCanvas
    xor si,si
fillPattern:
    mov ax,si
    and al,15
    mov canvas[si],al
    inc si
    cmp si,256
    jb fillPattern
    call UpdateDirty
    mov testCase,1
    call FileSave
    CHECK_OK
    CHECKB dirty,0
    call ClearCanvas
    CHECKB dirty,1
    call FileLoad
    CHECK_OK
    CHECKB dirty,0
    xor si,si
checkPattern:
    mov ax,si
    and al,15
    cmp canvas[si],al
    jne TestFail
    inc si
    cmp si,256
    jb checkPattern
    call FileExport
    CHECK_OK

    mov testCase,2
    ; Fail the second DOS write, as on a full disk. The previous save must
    ; still be loadable, while the unsaved drawing remains in memory.
    mov al,9
    call PaintPixel
    mov overwriteAllowed,1
    call InstallWriteFault
    call FileSave
    pushf
    call RestoreDosVector
    popf
    CHECK_ERROR
    call CheckPreserved
    call FileLoad
    CHECK_OK
    CHECKB canvas[0],0
    CHECKB dirty,0

    mov testCase,3
    mov al,9
    call PaintPixel
    mov activeFile,offset badMagic
    call FileLoad
    CHECK_ERROR
    call CheckPreserved
    mov testCase,4
    mov activeFile,offset shortFile
    call FileLoad
    CHECK_ERROR
    call CheckPreserved
    mov testCase,5
    mov activeFile,offset shortHead
    call FileLoad
    CHECK_ERROR
    call CheckPreserved
    mov testCase,6
    mov activeFile,offset badColor
    call FileLoad
    CHECK_ERROR
    call CheckPreserved
    mov testCase,7
    mov activeFile,offset extraFile
    call FileLoad
    CHECK_ERROR
    call CheckPreserved
    mov testCase,8
    mov activeFile,offset missingFile
    call FileLoad
    CHECK_ERROR
    call CheckPreserved
    mov testCase,9
    mov activeFile,offset badDirectory
    call FileLoad
    CHECK_ERROR
    call CheckPreserved
    mov testCase,10
    call UndoCanvas
    CHECKB canvas[0],0
    CHECKB dirty,0
    mov dx,offset okText
    mov ah,09h
    int 21h
    mov ax,4c00h
    int 21h
main endp

; Test-only DOS fault injection. All other calls chain to the original DOS.
oldDosVector dd 0
writeCountdown db 0
FaultInt21 proc far
    cmp ah,40h
    jne faultChain
    cmp byte ptr cs:writeCountdown,0
    je faultChain
    dec byte ptr cs:writeCountdown
    jnz faultChain
    push bp
    mov bp,sp
    or word ptr ss:[bp+6],1
    mov ax,112                     ; DOS disk full
    pop bp
    iret
faultChain:
    jmp dword ptr cs:oldDosVector
FaultInt21 endp

InstallWriteFault proc
    push ax
    push bx
    push dx
    push ds
    push es
    mov ax,3521h
    int 21h
    mov word ptr cs:oldDosVector,bx
    mov word ptr cs:oldDosVector+2,es
    push cs
    pop ds
    mov dx,offset FaultInt21
    mov ax,2521h
    int 21h
    mov byte ptr cs:writeCountdown,2
    pop es
    pop ds
    pop dx
    pop bx
    pop ax
    ret
InstallWriteFault endp

RestoreDosVector proc
    push ax
    push dx
    push ds
    lds dx,cs:oldDosVector
    mov ax,2521h
    int 21h
    pop ds
    pop dx
    pop ax
    ret
RestoreDosVector endp

CheckPreserved proc
    CHECKB canvas[0],9
    CHECKB canvas[255],15
    CHECKB dirty,1
    ret
CheckPreserved endp
TestFail proc
    mov dx,offset failText
    mov ah,09h
    int 21h
    mov dl,testCase
    add dl,'0'
    mov ah,02h
    int 21h
    mov ax,4c01h
    int 21h
TestFail endp
end main
