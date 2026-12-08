.8086
.model small
.stack 1000h
include CHECK.INC
.data
include STATE.INC
testCase db 0
okText db 'SAVE TESTS OK',13,10,'$'
failText db 'SAVE FAIL case: $'
lockText db 'LOCK'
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
    mov testCase,1
    call ScanSaves
    CHECK_OK
    CHECKW saveCount,6
    xor bx,bx
checkEmpty:
    cmp slotState[bx],0
    jne TestFail
    inc bx
    cmp bx,6
    jb checkEmpty
    xor bx,bx
fillSlots:
    mov selectedSave,bx
    mov ax,bx
    inc al
    call PaintPixel
    call FileSave
    CHECK_OK
    CHECKB dirty,0
    CHECKB overwriteAllowed,0
    inc bx
    cmp bx,6
    jb fillSlots
    call ScanSaves
    CHECK_OK
    CHECKW saveCount,6
    CHECKB slotGuard,0a5h
    xor bx,bx
checkOccupied:
    cmp slotState[bx],1
    jne TestFail
    inc bx
    cmp bx,6
    jb checkOccupied

    mov testCase,2
    mov selectedSave,1
    mov al,9
    call PaintPixel
    call FileSave
    CHECK_ERROR
    CHECKB canvas[0],9
    CHECKB dirty,1
    call GetSelectedSave
    mov activeFile,offset selectedPath
    call FileLoad
    CHECK_OK
    CHECKB canvas[0],2

    mov testCase,3
    mov al,9
    call PaintPixel
    mov overwriteAllowed,1
    call FileSave
    CHECK_OK
    CHECKB overwriteAllowed,0
    CHECKB dirty,0
    call FileLoad
    CHECK_OK
    CHECKB canvas[0],9

    mov testCase,4
    mov al,12
    call PaintPixel
    mov overwriteAllowed,1
    mov ax,0002h
    call InstallFault
    call FileSave
    pushf
    call RestoreHooks
    popf
    CHECK_ERROR
    CHECKB overwriteAllowed,0
    CHECKB canvas[0],12
    CHECKB dirty,1
    call FileLoad
    CHECK_OK
    CHECKB canvas[0],9

    mov testCase,5
    mov selectedSave,2
    call GetSelectedSave
    mov dx,offset slotTempPath
    xor cx,cx
    mov ah,3ch
    int 21h
    CHECK_OK
    mov fileHandle,ax
    mov dx,offset lockText
    mov cx,4
    call WriteBuffer
    CHECK_OK
    call CloseFile
    CHECK_OK
    mov al,11
    call PaintPixel
    mov overwriteAllowed,1
    call FileSave
    CHECK_ERROR
    CHECKB canvas[0],11
    CHECKB dirty,1
    mov dx,offset slotTempPath
    mov ax,3d00h
    int 21h
    CHECK_OK
    mov fileHandle,ax
    mov bx,ax
    mov dx,offset loadBuffer
    mov cx,4
    mov ah,3fh
    int 21h
    CHECK_OK
    cmp ax,4
    jne TestFail
    call CloseFile
    CHECKB loadBuffer[0],'L'
    CHECKB loadBuffer[1],'O'
    CHECKB loadBuffer[2],'C'
    CHECKB loadBuffer[3],'K'
    mov dx,offset slotTempPath
    mov ah,41h
    int 21h
    CHECK_OK
    mov activeFile,offset selectedPath
    call FileLoad
    CHECK_OK
    CHECKB canvas[0],3

    mov testCase,6
    mov selectedSave,6
    call GetSelectedSave
    CHECK_ERROR
    mov overwriteAllowed,1
    call FileSave
    CHECK_ERROR
    CHECKB overwriteAllowed,0
    CHECKB canvas[0],3
    CHECKB dirty,0

    mov testCase,7
    mov selectedSave,3
    call GetSelectedSave
    mov dx,offset selectedPath
    mov cx,1
    mov ax,4301h
    int 21h
    CHECK_OK
    mov al,7
    call PaintPixel
    mov overwriteAllowed,1
    call FileSave
    CHECK_ERROR
    CHECKB dirty,1
    xor cx,cx
    mov dx,offset selectedPath
    mov ax,4301h
    int 21h
    CHECK_OK
    mov activeFile,offset selectedPath
    call FileLoad
    CHECK_OK
    CHECKB canvas[0],4

    mov testCase,8
    mov selectedSave,4
    mov al,13
    call PaintPixel
    mov overwriteAllowed,1
    mov ax,0200h
    call InstallFault
    call FileSave
    pushf
    call RestoreHooks
    popf
    CHECK_ERROR
    CHECKB dirty,1
    CHECKB canvas[0],13
    call GetSelectedSave
    mov activeFile,offset selectedPath
    call FileLoad
    CHECK_OK
    CHECKB canvas[0],5
    call ScanSaves
    CHECK_OK
    CHECKW saveCount,6
    CHECKB slotGuard,0a5h
    mov dx,offset okText
    mov ah,09h
    int 21h
    mov ax,4c00h
    int 21h
main endp

oldDosVector dd 0
hooksInstalled db 0
writeCountdown db 0
renameCountdown db 0
TestInt21 proc far
    cmp ah,40h
    je faultWrite
    cmp ah,56h
    je faultRename
    jmp chainDos
faultWrite:
    cmp byte ptr cs:writeCountdown,0
    je chainDos
    dec byte ptr cs:writeCountdown
    jnz chainDos
    mov ax,112
    jmp faultReturn
faultRename:
    cmp byte ptr cs:renameCountdown,0
    je chainDos
    dec byte ptr cs:renameCountdown
    jnz chainDos
    mov ax,5
faultReturn:
    push bp
    mov bp,sp
    or word ptr ss:[bp+6],1
    pop bp
    iret
chainDos:
    jmp dword ptr cs:oldDosVector
TestInt21 endp
InstallFault proc
    push ax
    push bx
    push dx
    push ds
    push es
    mov byte ptr cs:writeCountdown,al
    mov byte ptr cs:renameCountdown,ah
    mov ax,3521h
    int 21h
    mov word ptr cs:oldDosVector,bx
    mov word ptr cs:oldDosVector+2,es
    push cs
    pop ds
    mov dx,offset TestInt21
    mov ax,2521h
    int 21h
    mov byte ptr cs:hooksInstalled,1
    pop es
    pop ds
    pop dx
    pop bx
    pop ax
    ret
InstallFault endp
RestoreHooks proc
    push ax
    push dx
    push ds
    cmp byte ptr cs:hooksInstalled,0
    je hooksDone
    lds dx,cs:oldDosVector
    mov ax,2521h
    int 21h
    mov byte ptr cs:hooksInstalled,0
hooksDone:
    pop ds
    pop dx
    pop ax
    ret
RestoreHooks endp
TestFail proc
    call RestoreHooks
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
