; VGA mode 13h: 320x200, byte-per-pixel memory at A000:0000.
; Only colors 0..15 are used. A cell occupies 8x8 pixels, with 6x6 fill.

; AL color, CX x, DX y, SI width, BP height. Clip to the visible frame.
FillRect proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    mov drawColor,al
    cmp cx,320
    jae rectDone
    cmp dx,200
    jae rectDone
    or si,si
    jz rectDone
    or bp,bp
    jz rectDone
    mov ax,320
    sub ax,cx
    cmp si,ax
    jbe rectWidthOK
    mov si,ax
rectWidthOK:
    mov ax,200
    sub ax,dx
    cmp bp,ax
    jbe rectHeightOK
    mov bp,ax
rectHeightOK:
    mov ax,0a000h
    mov es,ax
    mov ax,dx
    mov bx,320
    mul bx
    mov di,ax
    add di,cx
    mov bx,si
    mov dx,bp
    mov al,drawColor
    cld
rectRow:
    mov cx,bx
    rep stosb
    add di,320
    sub di,bx
    dec dx
    jnz rectRow
rectDone:
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
FillRect endp

; DS:SI = twelve 16-bit rows (leftmost pixel in bit 15).
; AL color, CX x, DX y, BP width (1..12). Preserve registers and clip.
BlitGlyph proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    mov glyphColor,al
    or bp,bp
    jz glyphDone
    cmp bp,12
    ja glyphDone
    cmp cx,320
    jae glyphDone
    cmp dx,200
    jae glyphDone
    mov ax,320
    sub ax,cx
    cmp bp,ax
    jbe glyphWidthOK
    mov bp,ax
glyphWidthOK:
    mov ax,200
    sub ax,dx
    cmp ax,12
    jbe glyphHeightOK
    mov ax,12
glyphHeightOK:
    mov glyphRows,ax
    mov ax,dx
    mov bx,320
    mul bx
    mov di,ax
    add di,cx
    mov ax,0a000h
    mov es,ax
    mov dx,glyphRows
    cld
glyphNextRow:
    lodsw
    mov bx,ax
    mov cx,bp
    mov al,glyphColor
glyphNextPixel:
    shl bx,1
    jnc glyphSkipPixel
    mov es:[di],al
glyphSkipPixel:
    inc di
    loop glyphNextPixel
    add di,320
    sub di,bp
    dec dx
    jnz glyphNextRow
glyphDone:
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
BlitGlyph endp

; CX x, DX y in pixels; BL color; DS:SI one-byte encoded UI text.
; ASCII occupies 6x12, CJK occupies 12x12. The font is embedded in FONT.INC.
UiText proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push bp
    mov textColor,bl
    cld
textNext:
    lodsb
    or al,al
    jz textDone
    xor ah,ah
    cmp ax,FONT_COUNT
    jb textKnownGlyph
    mov ax,'?'
textKnownGlyph:
    push si
    mov bx,ax
    xor ax,ax
    mov al,fontWidths[bx]
    mov bp,ax
    push ax
    mov ax,bx
    mov bx,FONT_STRIDE
    push dx
    mul bx
    pop dx
    mov si,offset fontBits
    add si,ax
    mov al,textColor
    call BlitGlyph
    pop ax
    add cx,ax
    jc textClipAdvance
    cmp cx,320
    jbe textAdvanceDone
textClipAdvance:
    mov cx,320
textAdvanceDone:
    pop si
    jmp textNext
textDone:
    pop bp
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
UiText endp

; Display AL as two hex digits at CX:DX in white.
HexText proc near
    push ax
    push bx
    push si
    mov ah,al
    and al,0fh
    xor bx,bx
    mov bl,al
    mov al,hexDigits[bx]
    mov numberText[1],al
    mov al,ah
    shr al,1
    shr al,1
    shr al,1
    shr al,1
    mov bl,al
    mov al,hexDigits[bx]
    mov numberText[0],al
    mov si,offset numberText
    mov bl,15
    call UiText
    pop si
    pop bx
    pop ax
    ret
HexText endp

DrawCanvas proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push bp
    mov cx,14
    mov dx,30
    mov si,132
    mov bp,132
    mov al,8
    call FillRect
    xor bx,bx
canvasNextCell:
    mov ax,bx
    and ax,15
    shl ax,1
    shl ax,1
    shl ax,1
    mov cx,ax
    add cx,17
    mov ax,bx
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    shl ax,1
    shl ax,1
    shl ax,1
    mov dx,ax
    add dx,33
    mov si,6
    mov bp,6
    mov al,canvas[bx]
    call FillRect
    inc bx
    cmp bx,CANVAS_SIZE
    jb canvasNextCell
    ; Highlight only the selected cell's border, keeping its real color.
    xor ax,ax
    mov al,cursorX
    shl ax,1
    shl ax,1
    shl ax,1
    mov cx,ax
    add cx,16
    xor ax,ax
    mov al,cursorY
    shl ax,1
    shl ax,1
    shl ax,1
    mov dx,ax
    add dx,32
    mov si,8
    mov bp,8
    mov al,15
    call FillRect
    inc cx
    inc dx
    mov si,6
    mov bp,6
    call CellOffset
    mov al,canvas[bx]
    call FillRect
    pop bp
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
DrawCanvas endp

DrawPalette proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push bp
    xor bx,bx
paletteNext:
    mov ax,bx
    and ax,7
    shl ax,1
    shl ax,1
    shl ax,1
    shl ax,1
    mov cx,ax
    add cx,168
    mov dx,48
    cmp bx,8
    jb palettePositioned
    add dx,24
palettePositioned:
    cmp bl,brushColor
    jne paletteInner
    sub cx,2
    sub dx,2
    mov si,16
    mov bp,16
    mov al,15
    call FillRect
    add cx,2
    add dx,2
paletteInner:
    mov si,12
    mov bp,12
    mov al,bl
    call FillRect
    ; Center a six-pixel digit inside each swatch, with contrasting ink.
    push cx
    add cx,3
    mov al,hexDigits[bx]
    mov paletteNumber,al
    mov si,offset paletteNumber
    push bx
    mov al,bl
    mov bl,15
    cmp al,7
    je paletteDarkInk
    cmp al,10
    jb paletteInkReady
paletteDarkInk:
    mov bl,0
paletteInkReady:
    call UiText
    pop bx
    pop cx
    inc bx
    cmp bx,16
    jb paletteNext
    pop bp
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
DrawPalette endp

DrawPreview proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push bp
    mov cx,166
    mov dx,110
    mov si,36
    mov bp,36
    mov al,8
    call FillRect
    xor bx,bx
previewNext:
    mov ax,bx
    and ax,15
    shl ax,1
    mov cx,ax
    add cx,168
    mov ax,bx
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    shl ax,1
    mov dx,ax
    add dx,112
    mov si,2
    mov bp,2
    mov al,canvas[bx]
    call FillRect
    inc bx
    cmp bx,CANVAS_SIZE
    jb previewNext
    pop bp
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
DrawPreview endp

; Append AX as decimal ASCII at ES:DI, without a NUL; advance DI.
AppendDecimal proc near
    push ax
    push bx
    push cx
    push dx
    mov bx,10
    xor cx,cx
decimalDivide:
    xor dx,dx
    div bx
    push dx
    inc cx
    or ax,ax
    jnz decimalDivide
decimalWrite:
    pop dx
    mov al,dl
    add al,'0'
    stosb
    loop decimalWrite
    pop dx
    pop cx
    pop bx
    pop ax
    ret
AppendDecimal endp

DrawSavePicker proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    push ds
    pop es
    cld
    mov cx,12
    mov dx,8
    mov bl,11
    mov si,offset loadPickerTitle
    cmp pickerMode,0
    je pickerDrawTitle
    mov si,offset savePickerTitle
pickerDrawTitle:
    call UiText
    mov di,offset counterText
    mov ax,selectedSave
    inc ax
    call AppendDecimal
    mov al,'/'
    stosb
    mov ax,SLOT_COUNT
    call AppendDecimal
    xor al,al
    stosb
    mov cx,252
    mov dx,8
    mov bl,7
    mov si,offset counterText
    call UiText
    xor bx,bx
pickerDrawRow:
    mov ax,bx
    mov cx,20
    mul cx
    mov dx,ax
    add dx,34
    cmp bx,selectedSave
    jne pickerRowText
    mov cx,8
    mov si,304
    mov bp,18
    mov al,8
    call FillRect
pickerRowText:
    add dx,2
    mov ax,bx
    add al,'1'
    mov slotRowLabel[4],al
    mov si,offset slotRowLabel
    mov cx,32
    push bx
    cmp bx,selectedSave
    mov bl,7
    jne pickerRowColor
    mov bl,15
pickerRowColor:
    call UiText
    pop bx
    mov al,slotState[bx]
    push bx
    mov bl,7
    mov si,offset slotEmptyText
    cmp al,0
    je pickerStateText
    mov bl,10
    mov si,offset slotUsedText
    cmp al,1
    je pickerStateText
    mov bl,12
    mov si,offset slotBlockedText
pickerStateText:
    mov cx,188
    call UiText
    pop bx
    inc bx
    cmp bx,SLOT_COUNT
    jb pickerDrawRow
    mov cx,12
    mov dx,164
    mov bl,14
    mov si,statusText
    call UiText
    mov dx,184
    mov bl,7
    mov si,offset pickerHelp
    call UiText
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
DrawSavePicker endp

RenderScreen proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push bp
    push es
    mov ax,0a000h
    mov es,ax
    xor di,di
    mov cx,64000
    mov al,1
    cld
    rep stosb
    mov cx,0
    mov dx,0
    mov si,320
    mov bp,28
    xor al,al
    call FillRect
    mov dx,164
    mov bp,36
    call FillRect
    cmp pickerOpen,0
    je renderEditor
    call DrawSavePicker
    jmp renderScreenDone
renderEditor:
    call DrawCanvas
    call DrawPalette
    call DrawPreview
    mov bl,11
    mov cx,16
    mov dx,0
    mov si,offset titleText
    call UiText
    mov bl,7
    mov dx,16
    mov si,offset subtitleText
    call UiText
    mov bl,10
    mov cx,248
    mov dx,0
    mov si,offset savedText
    cmp dirty,0
    je renderSaved
    mov bl,14
    mov si,offset modifiedText
renderSaved:
    call UiText
    mov bl,11
    mov cx,168
    mov dx,32
    mov si,offset paletteText
    call UiText
    mov dx,96
    mov si,offset brushText
    call UiText
    mov cx,198
    mov al,brushColor
    call HexText
    mov bl,7
    mov cx,216
    mov dx,108
    mov si,offset paintText
    call UiText
    mov dx,124
    mov si,offset eraseText
    call UiText
    mov dx,140
    mov si,offset undoText
    call UiText
    mov dx,152
    mov si,offset clearText
    call UiText
    mov cx,232
    mov dx,96
    mov si,offset coordinateText
    call UiText
    mov cx,244
    mov al,cursorX
    call HexText
    mov cx,274
    mov al,cursorY
    call HexText
    mov bl,14
    mov cx,12
    mov dx,164
    mov si,statusText
    call UiText
    mov bl,15
    mov dx,176
    mov si,offset fileKeysText
    call UiText
    mov bl,7
    mov dx,188
    mov si,offset moveKeysText
    call UiText
renderScreenDone:
    pop es
    pop bp
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    ret
RenderScreen endp
