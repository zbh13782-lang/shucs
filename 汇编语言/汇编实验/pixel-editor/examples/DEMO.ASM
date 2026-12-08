; A separate DOS program that consumes the editor's exported SPRITE.INC.
.8086
.model small
.stack 100h
.data
include SPRITE.INC
caption db 'EXPORTED SPRITE / PRESS ANY KEY',0
.code
main proc
    mov ax,@data
    mov ds,ax
    mov ax,0013h
    int 10h
    mov ax,0a000h
    mov es,ax
    xor di,di
    mov cx,64000
    xor al,al
    cld
    rep stosb
    xor bx,bx
demoPixel:
    ; Tile origin = (96+x*8, 32+y*8), so the 16x16 image is 128x128.
    mov ax,bx
    and ax,15
    shl ax,1
    shl ax,1
    shl ax,1
    add ax,96
    mov di,ax
    mov ax,bx
    shr ax,1
    shr ax,1
    shr ax,1
    shr ax,1
    shl ax,1
    shl ax,1
    shl ax,1
    add ax,32
    mov cx,320
    mul cx
    add di,ax
    mov al,sprite_pixels[bx]
    mov dx,8
demoTileRow:
    mov cx,8
    rep stosb
    add di,312
    dec dx
    jnz demoTileRow
    inc bx
    cmp bx,SPRITE_WIDTH*SPRITE_HEIGHT
    jb demoPixel
    mov dx,1605h
    xor bh,bh
    mov ah,02h
    int 10h
    mov si,offset caption
    mov bl,15
demoText:
    lodsb
    or al,al
    jz demoWait
    mov ah,0eh
    int 10h
    jmp demoText
demoWait:
    xor ah,ah
    int 16h
    mov ax,0003h
    int 10h
    mov ax,4c00h
    int 21h
main endp
end main
