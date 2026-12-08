.8086
.model small
.stack 1000h
include CHECK.INC
.data
include STATE.INC
testCase db 0
okText db 'CORE TESTS OK',13,10,'$'
failText db 'CORE FAIL case: $'
.code
include CORE.INC

main proc
    mov ax,@data
    mov ds,ax
    mov es,ax
    cld
    mov testCase,1
    call InitCanvas
    CHECKB cursorX,0
    CHECKB cursorY,0
    CHECKB brushColor,4
    CHECKB dirty,0
    CHECKB undoValid,0
    CHECKB canvas[0],0
    CHECKB canvas[255],0

    mov testCase,2
    mov ah,4bh
    call MoveCursor
    mov ah,48h
    call MoveCursor
    CHECKB cursorX,0
    CHECKB cursorY,0
    mov cursorX,15
    mov cursorY,15
    mov ah,4dh
    call MoveCursor
    mov ah,50h
    call MoveCursor
    CHECKB cursorX,15
    CHECKB cursorY,15

    mov testCase,3
    mov ah,4bh
    call MoveCursor
    mov ah,48h
    call MoveCursor
    CHECKB cursorX,14
    CHECKB cursorY,14
    mov ah,4dh
    call MoveCursor
    mov ah,50h
    call MoveCursor
    mov al,15
    call PaintPixel
    CHECKB canvas[255],15
    CHECKB canvas[254],0
    CHECKB canvas[239],0
    CHECKB dirty,1

    mov testCase,4
    mov al,15
    call PaintPixel
    call UndoCanvas
    CHECKB canvas[255],0
    CHECKB dirty,0
    call UndoCanvas
    CHECKB canvas[255],15
    CHECKB dirty,1

    mov testCase,5
    xor al,al
    call PaintPixel
    CHECKB canvas[255],0
    call UndoCanvas
    CHECKB canvas[255],15
    call MarkSaved
    CHECKB dirty,0
    call UndoCanvas
    CHECKB canvas[255],0
    CHECKB dirty,1
    call UndoCanvas
    CHECKB canvas[255],15
    CHECKB dirty,0

    mov testCase,6
    call ClearCanvas
    CHECKB canvas[255],0
    CHECKB dirty,1
    call ClearCanvas
    call UndoCanvas
    CHECKB canvas[255],15
    CHECKB dirty,0

    mov testCase,7
    mov brushColor,15
    call NextBrush
    CHECKB brushColor,0
    call PrevBrush
    CHECKB brushColor,15
    call PrevBrush
    CHECKB brushColor,14

    mov testCase,8
    call InitCanvas
    call UndoCanvas
    CHECKB canvas[0],0
    CHECKB undoValid,0
    mov cursorX,3
    mov cursorY,5
    mov al,9
    call PaintPixel
    CHECKB canvas[83],9
    CHECKB canvas[82],0
    CHECKB canvas[84],0
    mov dx,offset okText
    mov ah,09h
    int 21h
    mov ax,4c00h
    int 21h
main endp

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
