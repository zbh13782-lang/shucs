; Pixel Studio: an original MASM 8086 course project.
; Build with MASM.EXE PIXEL.ASM; then LINK.EXE PIXEL.OBJ;
.8086
.model small
.stack 1000h
.data
include STATE.INC
include UIDATA.INC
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
    mov ah,0fh
    int 10h
    mov oldMode,al
    mov ax,0013h
    int 10h
editorRefresh:
    call RenderScreen
    xor ah,ah
    int 16h
    call HandleKey
    cmp exitRequested,0
    je editorRefresh
    xor ah,ah
    mov al,oldMode
    int 10h
    mov ax,4c00h
    int 21h
main endp
end main
