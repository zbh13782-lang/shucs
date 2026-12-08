.8086
.model small
.stack 1000h
include CHECK.INC
.data
include STATE.INC
include UIDATA.INC
testCase db 0
okText db 'UI TESTS OK',13,10,'$'
failText db 'UI FAIL case: $'
testGlyph dw 0f000h,09000h,0a000h,0c000h,0fff0h,08010h
          dw 08010h,0fff0h,0c000h,0a000h,09000h,0f000h
testMixedText db 128,'S',0
expectedActivePath db SAVE_PATH_SIZE dup(0)
badArchivePath db 'BADMAG.PIX',0
badSlotPath db 'SAVE6.PIX',0
.code
include CORE.INC
include FILES.INC
include SAVES.INC
include INPUT.INC
include DRAW.INC
main proc
    mov ax,@data
    mov ds,ax
    mov es,ax
    cld
    call InitCanvas
    mov testCase,1
    mov ax,0020h
    call HandleKey
    CHECKB canvas[0],4
    CHECKB dirty,1
    mov ax,4d00h
    call HandleKey
    CHECKB cursorX,1
    mov ax,005dh
    call HandleKey
    CHECKB brushColor,5
    mov ax,0020h
    call HandleKey
    CHECKB canvas[1],5
    mov ax,5300h
    call HandleKey
    CHECKB canvas[1],0
    mov ax,0055h
    call HandleKey
    CHECKB canvas[1],5

    mov testCase,2
    mov ax,0063h
    call HandleKey
    CHECKB pendingAction,1
    CHECKB canvas[0],4
    mov ax,4d00h
    call HandleKey
    CHECKB cursorX,1
    mov ax,006eh
    call HandleKey
    CHECKB pendingAction,0
    CHECKB canvas[0],4
    mov ax,0043h
    call HandleKey
    mov ax,0059h
    call HandleKey
    CHECKB canvas[0],0
    CHECKB canvas[1],0
    mov ax,0075h
    call HandleKey
    CHECKB canvas[0],4

    mov testCase,3
    mov ax,0073h
    call HandleKey
    CHECKB pickerOpen,1
    CHECKB pickerMode,1
    CHECKB dirty,1
    mov ax,0031h
    call HandleKey
    mov ax,000dh
    call HandleKey
    CHECKB pickerOpen,0
    CHECKB dirty,0
    mov ax,001bh
    call HandleKey
    CHECKB exitRequested,1
    mov exitRequested,0
    mov ax,005dh
    call HandleKey
    mov ax,0020h
    call HandleKey
    CHECKB canvas[1],6
    mov ax,0073h
    call HandleKey
    mov ax,000dh
    call HandleKey
    CHECKB pendingAction,4
    CHECKB dirty,1
    mov ax,006eh
    call HandleKey
    CHECKB pickerOpen,1
    CHECKB pendingAction,0
    CHECKB overwriteAllowed,0
    mov ax,0032h
    call HandleKey
    CHECKW selectedSave,1
    mov ax,000dh
    call HandleKey
    CHECKB pickerOpen,0
    CHECKB dirty,0
    mov ax,005dh
    call HandleKey
    mov ax,0020h
    call HandleKey
    CHECKB canvas[1],7
    mov ax,006ch
    call HandleKey
    CHECKB pickerOpen,1
    CHECKB pickerMode,0
    mov ax,0031h
    call HandleKey
    mov ax,0020h
    call HandleKey
    CHECKB canvas[1],7
    mov ax,000dh
    call HandleKey
    CHECKB pendingAction,2
    mov ax,006eh
    call HandleKey
    CHECKB pickerOpen,1
    CHECKB dirty,1
    mov ax,001bh
    call HandleKey
    CHECKB pickerOpen,0
    mov ax,006ch
    call HandleKey
    mov ax,0031h
    call HandleKey
    mov ax,000dh
    call HandleKey
    mov ax,0079h
    call HandleKey
    CHECKB pickerOpen,0
    CHECKB canvas[1],5
    CHECKB dirty,0
    mov ax,005dh
    call HandleKey
    mov ax,0020h
    call HandleKey
    CHECKB canvas[1],8
    mov ax,0073h
    call HandleKey
    mov ax,000dh
    call HandleKey
    CHECKB pendingAction,4
    mov ax,0079h
    call HandleKey
    CHECKB pickerOpen,0
    CHECKB dirty,0
    CHECKB overwriteAllowed,0
    mov ax,006ch
    call HandleKey
    mov ax,000dh
    call HandleKey
    CHECKB canvas[1],8

    mov testCase,4
    mov ax,005dh
    call HandleKey
    mov ax,0020h
    call HandleKey
    mov ax,001bh
    call HandleKey
    CHECKB pendingAction,3
    CHECKB exitRequested,0
    mov ax,006eh
    call HandleKey
    CHECKB pendingAction,0
    CHECKB exitRequested,0
    mov ax,001bh
    call HandleKey
    mov ax,0079h
    call HandleKey
    CHECKB exitRequested,1

    mov testCase,5
    mov ax,0013h
    int 10h
    mov ax,0a000h
    mov es,ax
    mov di,64000
    mov cx,1536
    mov al,0ffh
    rep stosb
    call RenderScreen
    CHECKB es:[10577],4
    CHECKB es:[36008],4
    CHECKB es:[36009],4
    CHECKB es:[64000],0ffh
    CHECKB es:[65535],0ffh

    mov testCase,6
    mov cx,8
    mov dx,8
    mov si,20
    mov bp,12
    xor al,al
    call FillRect
    mov si,offset testGlyph
    mov bp,12
    mov al,10
    call BlitGlyph
    mov si,offset testGlyph
    mov di,2568
    mov bp,12
checkGlyphRow:
    lodsw
    mov bx,ax
    mov cx,12
checkGlyphPixel:
    xor al,al
    shl bx,1
    jnc checkGlyphColor
    mov al,10
checkGlyphColor:
    cmp es:[di],al
    jne TestFail
    inc di
    loop checkGlyphPixel
    add di,308
    dec bp
    jnz checkGlyphRow

    mov testCase,7
    mov cx,318
    mov dx,198
    mov si,2
    mov bp,2
    xor al,al
    call FillRect
    mov si,offset testGlyph
    mov bp,12
    mov al,13
    call BlitGlyph
    CHECKB es:[63678],13
    CHECKB es:[63679],13
    CHECKB es:[63998],13
    CHECKB es:[63999],0
    CHECKB es:[64000],0ffh
    CHECKB es:[65535],0ffh
    mov testCase,8
    mov cx,8
    mov dx,40
    mov si,32
    mov bp,12
    xor al,al
    call FillRect
    mov si,offset testMixedText
    mov bl,11
    call UiText
    mov si,offset fontBits+128*24
    mov di,12808
    mov bp,12
    call CheckTextGlyph
    mov si,offset fontBits+'S'*24
    mov di,12820
    mov bp,6
    call CheckTextGlyph
    mov testCase,9
    call ScanSaves
    CHECKW saveCount,6
    mov selectedSave,0
    mov pickerOpen,1
    mov pickerMode,0
    call RenderScreen
    CHECKB es:[10888],8
    CHECKB es:[64000],0ffh
    CHECKB es:[65535],0ffh
    mov ax,0036h
    call HandleKey
    CHECKW selectedSave,5
    mov ax,000dh
    call HandleKey
    CHECKB pickerOpen,1
    CHECKB pendingAction,0
    mov ax,001bh
    call HandleKey
    CHECKB pickerOpen,0

    mov testCase,10
    mov pickerOpen,1
    mov ax,4700h
    call HandleKey
    CHECKW selectedSave,0
    mov ax,4800h
    call HandleKey
    CHECKW selectedSave,0
    mov ax,5000h
    call HandleKey
    CHECKW selectedSave,1
    mov ax,4f00h
    call HandleKey
    CHECKW selectedSave,5
    mov ax,5000h
    call HandleKey
    CHECKW selectedSave,5
    mov ax,0033h
    call HandleKey
    CHECKW selectedSave,2
    mov ax,0031h
    call HandleKey
    CHECKW selectedSave,0
    mov ax,001bh
    call HandleKey

    mov testCase,11
    push ds
    pop es
    mov si,activeFile
    mov di,offset expectedActivePath
    mov cx,SAVE_PATH_SIZE
    rep movsb
    mov dx,offset badArchivePath
    mov di,offset badSlotPath
    mov ah,56h
    int 21h
    CHECK_OK
    mov selectedSave,5
    call ScanSaves
    call LoadChosenSave
    mov si,activeFile
    mov di,offset expectedActivePath
    mov cx,SAVE_PATH_SIZE
    repe cmpsb
    jne TestFail
    mov ax,0003h
    int 10h
    mov dx,offset okText
    mov ah,09h
    int 21h
    mov ax,4c00h
    int 21h
main endp
CheckTextGlyph proc
    mov dx,12
textCheckRow:
    lodsw
    mov bx,ax
    mov cx,bp
textCheckPixel:
    xor al,al
    shl bx,1
    jnc textCheckColor
    mov al,11
textCheckColor:
    cmp es:[di],al
    jne TestFail
    inc di
    loop textCheckPixel
    add di,320
    sub di,bp
    dec dx
    jnz textCheckRow
    ret
CheckTextGlyph endp
TestFail proc
    mov ax,0003h
    int 10h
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
