; Six fixed slots with exclusive temporary files and recoverable replacement.

; AX is a zero-based slot index. Preserve inputs and return CF if out of range.
BuildSlotPath proc near
    push ax
    cmp ax,SLOT_COUNT
    jae slotPathBad
    add al,'1'
    mov selectedPath[4],al
    mov slotTempPath[4],al
    mov slotBackupPath[4],al
    mov slotLabel[4],al
    pop ax
    clc
    ret
slotPathBad:
    pop ax
    stc
    ret
BuildSlotPath endp

GetSelectedSave proc near
    push ax
    mov ax,selectedSave
    call BuildSlotPath
    pop ax
    ret
GetSelectedSave endp

; Enumerate the six names only. No legacy/time archives are modified.
ScanSaves proc near
    push ax
    push bx
    push cx
    push dx
    mov saveCount,SLOT_COUNT
    mov scanFailed,0
    cmp selectedSave,SLOT_COUNT
    jb slotScanStart
    mov selectedSave,0
slotScanStart:
    xor bx,bx
slotScanNext:
    mov ax,bx
    call BuildSlotPath
    mov dx,offset selectedPath
    mov ax,4300h
    int 21h
    jc slotScanMissing
    test cx,10h
    jnz slotScanUnavailable
    mov slotState[bx],1
    jmp slotScanAdvance
slotScanMissing:
    cmp ax,2
    jne slotScanUnavailable
    mov slotState[bx],0
    jmp slotScanAdvance
slotScanUnavailable:
    mov slotState[bx],2
    mov scanFailed,1
slotScanAdvance:
    inc bx
    cmp bx,SLOT_COUNT
    jb slotScanNext
    call GetSelectedSave
    pop dx
    pop cx
    pop bx
    pop ax
    cmp scanFailed,0
    jne slotScanBad
    clc
    ret
slotScanBad:
    stc
    ret
ScanSaves endp

; selectedSave chooses SAVE1.PIX..SAVE6.PIX.
; Existing targets require overwriteAllowed=1. Consume that flag on any result.
FileSave proc near
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    push es
    call GetSelectedSave
    jc slotSaveBad
    push ds
    pop es
    cld
    mov backupMade,0
    mov slotHadFile,0
    ; Exclusive TMP creation also serializes writers of the same slot.
    mov dx,offset slotTempPath
    xor cx,cx
    mov ah,5bh
    int 21h
    jc slotSaveBad
    mov fileHandle,ax
    mov dx,offset selectedPath
    mov ax,4300h
    int 21h
    jc slotTargetMissing
    test cx,11h                 ; refuse directories and read-only targets
    jnz slotSaveCloseBad
    mov slotHadFile,1
    cmp overwriteAllowed,1
    jne slotSaveCloseBad
    jmp slotWriteNew
slotTargetMissing:
    cmp ax,2
    jne slotSaveCloseBad
slotWriteNew:
    mov dx,offset nativeHeader
    mov cx,8
    call WriteBuffer
    jc slotSaveCloseBad
    mov dx,offset canvas
    mov cx,CANVAS_SIZE
    call WriteBuffer
    jc slotSaveCloseBad
    call CloseFile
    jc slotSaveCloseBad
    cmp slotHadFile,0
    je slotInstallNew
    mov dx,offset slotBackupPath
    mov ah,41h
    int 21h
    jnc slotBackupReady
    cmp ax,2
    jne slotSaveDeleteTemp
slotBackupReady:
    mov dx,offset selectedPath
    mov di,offset slotBackupPath
    mov ah,56h
    int 21h
    jc slotSaveDeleteTemp
    mov backupMade,1
slotInstallNew:
    mov dx,offset slotTempPath
    mov di,offset selectedPath
    mov ah,56h
    int 21h
    jc slotRestoreBackup
    mov si,offset selectedPath
    mov di,offset lastSavePath
    mov cx,SAVE_PATH_SIZE
    rep movsb
    mov activeFile,offset lastSavePath
    mov bx,selectedSave
    mov slotState[bx],1
    call MarkSaved
    mov overwriteAllowed,0
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    clc
    ret
slotSaveCloseBad:
    call CloseFile
    jmp slotSaveDeleteTemp
slotRestoreBackup:
    cmp backupMade,0
    je slotSaveDeleteTemp
    mov dx,offset slotBackupPath
    mov di,offset selectedPath
    mov ah,56h
    int 21h
    jnc slotSaveDeleteTemp
    ; Retain BAK for recovery if even the rollback rename fails.
    mov dirty,1
slotSaveDeleteTemp:
    ; Only delete the temporary file exclusively created by this call.
    mov dx,offset slotTempPath
    mov ah,41h
    int 21h
slotSaveBad:
    mov overwriteAllowed,0
    pop es
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    stc
    ret
FileSave endp
