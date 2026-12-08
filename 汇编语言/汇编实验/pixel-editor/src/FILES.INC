; DOS file routines. Public calls preserve registers and return CF on error.

; Write CX bytes at DS:DX, handling short writes without truncating data.
WriteBuffer proc near
    push ax
    push bx
    push cx
    push dx
    or cx,cx
    jz writeGood
writeMore:
    mov bx,fileHandle
    mov ah,40h
    int 21h
    jc writeBad
    or ax,ax
    jz writeBad
    cmp ax,cx
    ja writeBad
    add dx,ax
    sub cx,ax
    jnz writeMore
writeGood:
    pop dx
    pop cx
    pop bx
    pop ax
    clc
    ret
writeBad:
    pop dx
    pop cx
    pop bx
    pop ax
    stc
    ret
WriteBuffer endp

CloseFile proc near
    push ax
    push bx
    mov bx,fileHandle
    mov ah,3eh
    int 21h
    pop bx
    pop ax
    ret
CloseFile endp

; Fixed-slot FileSave is defined in SAVES.INC.


; Read into scratch memory first. Only a completely valid file is committed.
FileLoad proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push es
    mov dx,activeFile
    mov ax,3d00h
    int 21h
    jc loadBad
    mov fileHandle,ax
    mov bx,ax
    mov dx,offset loadBuffer
    mov cx,265
    mov ah,3fh
    int 21h
    jc loadCloseBad
    cmp ax,264
    jne loadCloseBad
    call CloseFile
    jc loadBad
    push ds
    pop es
    cld
    mov si,offset loadBuffer
    mov di,offset nativeHeader
    mov cx,8
    repe cmpsb
    jne loadBad
    mov si,offset loadBuffer+8
    mov cx,CANVAS_SIZE
loadCheckColors:
    lodsb
    cmp al,15
    ja loadBad
    loop loadCheckColors
    call SnapshotCanvas
    mov si,offset loadBuffer+8
    mov di,offset canvas
    mov cx,CANVAS_SIZE
    rep movsb
    call MarkSaved
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    clc
    ret
loadCloseBad:
    call CloseFile
loadBad:
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    stc
    ret
FileLoad endp

; Append a zero-terminated string to ES:DI, excluding the terminator.
AppendText proc near
    push ax
    push si
appendNext:
    lodsb
    or al,al
    jz appendDone
    stosb
    jmp appendNext
appendDone:
    pop si
    pop ax
    ret
AppendText endp

FileExport proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push es
    push ds
    pop es
    cld
    mov di,offset exportBuffer
    mov si,offset exportHeader
    call AppendText
    xor bx,bx
exportNextRow:
    mov si,offset exportRow
    call AppendText
    mov cx,16
exportNextPixel:
    mov al,'0'
    stosb
    push bx
    mov al,canvas[bx]
    xor bx,bx
    mov bl,al
    mov al,hexDigits[bx]
    stosb
    pop bx
    mov al,'h'
    stosb
    inc bx
    cmp cx,1
    je exportEndRow
    mov al,','
    stosb
    mov al,' '
    stosb
    loop exportNextPixel
exportEndRow:
    mov al,13
    stosb
    mov al,10
    stosb
    cmp bx,CANVAS_SIZE
    jb exportNextRow
    sub di,offset exportBuffer
    mov dx,offset exportName
    xor cx,cx
    mov ah,3ch
    int 21h
    jc exportBad
    mov fileHandle,ax
    mov dx,offset exportBuffer
    mov cx,di
    call WriteBuffer
    jc exportCloseBad
    call CloseFile
    jc exportBad
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    clc
    ret
exportCloseBad:
    call CloseFile
exportBad:
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    stc
    ret
FileExport endp
