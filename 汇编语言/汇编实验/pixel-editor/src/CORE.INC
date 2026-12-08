; All editing procedures use DS application data and only 8086 instructions.

InitCanvas proc near
    push ax
    push cx
    push di
    push es
    push ds
    pop es
    cld
    xor ax,ax
    mov di,offset canvas
    mov cx,CANVAS_SIZE*3
    rep stosb
    mov cursorX,0
    mov cursorY,0
    mov brushColor,4
    mov dirty,0
    mov undoValid,0
    pop es
    pop di
    pop cx
    pop ax
    ret
InitCanvas endp

; AH is a BIOS keyboard scan code. Movement clamps at the edges.
MoveCursor proc near
    cmp ah,4bh
    je moveLeft
    cmp ah,4dh
    je moveRight
    cmp ah,48h
    je moveUp
    cmp ah,50h
    je moveDown
    ret
moveLeft:
    cmp cursorX,0
    je moveDone
    dec cursorX
    ret
moveRight:
    cmp cursorX,15
    je moveDone
    inc cursorX
    ret
moveUp:
    cmp cursorY,0
    je moveDone
    dec cursorY
    ret
moveDown:
    cmp cursorY,15
    je moveDone
    inc cursorY
moveDone:
    ret
MoveCursor endp

; BX = y*16+x. Preserve AX so AL may still contain a paint color.
CellOffset proc near
    push ax
    xor bx,bx
    mov bl,cursorY
    shl bx,1
    shl bx,1
    shl bx,1
    shl bx,1
    xor ax,ax
    mov al,cursorX
    add bx,ax
    pop ax
    ret
CellOffset endp

SnapshotCanvas proc near
    push cx
    push si
    push di
    push es
    push ds
    pop es
    cld
    mov si,offset canvas
    mov di,offset undoPixels
    mov cx,CANVAS_SIZE
    rep movsb
    mov undoValid,1
    pop es
    pop di
    pop si
    pop cx
    ret
SnapshotCanvas endp

; Paint a color in AL. Painting the same color leaves undo intact.
PaintPixel proc near
    push bx
    cmp al,15
    ja paintDone
    call CellOffset
    cmp canvas[bx],al
    je paintDone
    call SnapshotCanvas
    mov canvas[bx],al
    call UpdateDirty
paintDone:
    pop bx
    ret
PaintPixel endp

ClearCanvas proc near
    push ax
    push cx
    push si
    push di
    push es
    mov si,offset canvas
    mov cx,CANVAS_SIZE
clearCheck:
    cmp byte ptr [si],0
    jne clearChanged
    inc si
    loop clearCheck
    jmp clearDone
clearChanged:
    call SnapshotCanvas
    push ds
    pop es
    cld
    xor ax,ax
    mov di,offset canvas
    mov cx,CANVAS_SIZE
    rep stosb
    call UpdateDirty
clearDone:
    pop es
    pop di
    pop si
    pop cx
    pop ax
    ret
ClearCanvas endp

; Swap buffers: pressing U a second time redoes the previous operation.
UndoCanvas proc near
    push ax
    push cx
    push si
    cmp undoValid,0
    je undoDone
    xor si,si
    mov cx,CANVAS_SIZE
undoLoop:
    mov al,canvas[si]
    xchg al,undoPixels[si]
    mov canvas[si],al
    inc si
    loop undoLoop
    call UpdateDirty
undoDone:
    pop si
    pop cx
    pop ax
    ret
UndoCanvas endp

NextBrush proc near
    inc brushColor
    and brushColor,0fh
    ret
NextBrush endp

PrevBrush proc near
    dec brushColor
    and brushColor,0fh
    ret
PrevBrush endp

MarkSaved proc near
    push cx
    push si
    push di
    push es
    push ds
    pop es
    cld
    mov si,offset canvas
    mov di,offset savedPixels
    mov cx,CANVAS_SIZE
    rep movsb
    mov dirty,0
    pop es
    pop di
    pop si
    pop cx
    ret
MarkSaved endp

; Compare bytes instead of toggling a flag: undo after save stays accurate.
UpdateDirty proc near
    push cx
    push si
    push di
    push es
    push ds
    pop es
    cld
    mov si,offset canvas
    mov di,offset savedPixels
    mov cx,CANVAS_SIZE
    repe cmpsb
    mov dirty,0
    je dirtyDone
    mov dirty,1
dirtyDone:
    pop es
    pop di
    pop si
    pop cx
    ret
UpdateDirty endp
