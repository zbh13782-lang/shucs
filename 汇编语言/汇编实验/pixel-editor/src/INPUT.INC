; AX is the BIOS keyboard result (AH scan code, AL ASCII).
; Confirmation is a state machine, so ignored keys cannot edit the canvas.
HandleKey proc near
    cmp al,'A'
    jb keyNormalized
    cmp al,'Z'
    ja keyNormalized
    add al,32
keyNormalized:
    cmp pendingAction,0
    jne keyConfirm
    cmp pickerOpen,0
    je keyEditor
    call HandlePickerKey
    ret
keyEditor:
    cmp ah,48h
    je keyMove
    cmp ah,50h
    je keyMove
    cmp ah,4bh
    je keyMove
    cmp ah,4dh
    je keyMove
    cmp ah,53h
    je keyErase
    cmp al,8
    je keyErase
    cmp al,' '
    je keyPaint
    cmp al,'['
    je keyPrev
    cmp al,']'
    je keyNext
    cmp al,'u'
    je keyUndo
    cmp al,'c'
    je keyClear
    cmp al,'s'
    je keySave
    cmp al,'l'
    je keyLoad
    cmp al,'e'
    je keyExport
    cmp al,27
    je keyQuit
    ret
keyMove:
    call MoveCursor
    ret
keyPaint:
    mov al,brushColor
    call PaintPixel
    mov statusText,offset msgPaint
    ret
keyErase:
    xor al,al
    call PaintPixel
    mov statusText,offset msgErase
    ret
keyPrev:
    call PrevBrush
    mov statusText,offset msgColor
    ret
keyNext:
    call NextBrush
    mov statusText,offset msgColor
    ret
keyUndo:
    mov statusText,offset msgNoUndo
    cmp undoValid,0
    je keyDone
    call UndoCanvas
    mov statusText,offset msgUndo
    ret
keyClear:
    mov pendingAction,1
    mov statusText,offset msgClearAsk
    ret
keySave:
    mov al,1
    call OpenSlotPicker
    ret
keyLoad:
    xor al,al
    call OpenSlotPicker
    ret
keyDoLoad:
    call LoadChosenSave
    ret
keyDoOverwrite:
    mov overwriteAllowed,1
    call SaveChosenSlot
    ret
keyExport:
    call FileExport
    jc keyExportBad
    mov statusText,offset msgExported
    ret
keyExportBad:
    mov statusText,offset msgExportFail
    ret
keyQuit:
    cmp dirty,0
    je keyDoQuit
    mov pendingAction,3
    mov statusText,offset msgQuitAsk
    ret
keyDoQuit:
    mov exitRequested,1
keyDone:
    ret
keyConfirm:
    cmp al,'n'
    je keyCancel
    cmp al,27
    je keyCancel
    cmp al,'y'
    jne keyDone
    mov al,pendingAction
    mov pendingAction,0
    cmp al,1
    je keyDoClear
    cmp al,2
    je keyDoLoad
    cmp al,4
    je keyDoOverwrite
    cmp al,3
    je keyDoQuit
    ret
keyDoClear:
    call ClearCanvas
    mov statusText,offset msgCleared
    ret
keyCancel:
    mov overwriteAllowed,0
    mov pendingAction,0
    mov statusText,offset msgCancel
    ret
HandleKey endp

 ; AL: 1 save mode, 0 load mode. All six slots remain visible.
OpenSlotPicker proc near
    mov pickerMode,al
    mov overwriteAllowed,0
    call ScanSaves
    mov pickerOpen,1
    jc pickerScanBad
    call SetPickerPrompt
    ret
pickerScanBad:
    mov statusText,offset msgListFail
    ret
OpenSlotPicker endp

SetPickerPrompt proc near
    mov statusText,offset msgChooseLoad
    cmp pickerMode,0
    je pickerPromptDone
    mov statusText,offset msgChooseSave
pickerPromptDone:
    ret
SetPickerPrompt endp

SaveChosenSlot proc near
    call FileSave
    jc chosenSaveBad
    mov pickerOpen,0
    mov si,offset msgSaved
    call SetArchiveStatus
    ret
chosenSaveBad:
    call ScanSaves
    mov statusText,offset msgSaveFail
    ret
SaveChosenSlot endp

LoadChosenSave proc near
    push ax
    push bx
    push cx
    push si
    push di
    push es
    call GetSelectedSave
    jc chosenLoadBad
    mov bx,activeFile
    mov activeFile,offset selectedPath
    call FileLoad
    jc chosenRestorePath
    push ds
    pop es
    cld
    mov si,offset selectedPath
    mov di,offset loadedSavePath
    mov cx,SAVE_PATH_SIZE
    rep movsb
    mov activeFile,offset loadedSavePath
    mov pickerOpen,0
    mov si,offset msgLoaded
    call SetArchiveStatus
    jmp chosenLoadDone
chosenRestorePath:
    mov activeFile,bx
chosenLoadBad:
    call ScanSaves
    mov statusText,offset msgLoadFail
chosenLoadDone:
    pop es
    pop di
    pop si
    pop cx
    pop bx
    pop ax
    ret
LoadChosenSave endp

HandlePickerKey proc near
    cmp al,27
    je pickerCancel
    cmp ah,48h
    je pickerUp
    cmp ah,50h
    je pickerDown
    cmp ah,47h
    je pickerHome
    cmp ah,4fh
    je pickerEnd
    cmp al,13
    je pickerChoose
    cmp al,'1'
    jb pickerKeyDone
    cmp al,'6'
    ja pickerKeyDone
    sub al,'1'
    xor ah,ah
    mov selectedSave,ax
    jmp pickerMoved
pickerUp:
    cmp selectedSave,0
    je pickerKeyDone
    dec selectedSave
    jmp pickerMoved
pickerDown:
    cmp selectedSave,SLOT_COUNT-1
    jae pickerKeyDone
    inc selectedSave
    jmp pickerMoved
pickerHome:
    mov selectedSave,0
    jmp pickerMoved
pickerEnd:
    mov selectedSave,SLOT_COUNT-1
pickerMoved:
    call SetPickerPrompt
pickerKeyDone:
    ret
pickerChoose:
    ; Recheck occupancy immediately before choosing an action.
    call ScanSaves
    mov bx,selectedSave
    cmp slotState[bx],2
    je pickerBlocked
    cmp pickerMode,1
    je pickerChooseSave
    cmp slotState[bx],0
    je pickerEmpty
    cmp dirty,0
    je pickerLoadNow
    mov pendingAction,2
    mov statusText,offset msgLoadAsk
    ret
pickerLoadNow:
    call LoadChosenSave
    ret
pickerChooseSave:
    cmp slotState[bx],0
    je pickerSaveEmpty
    mov pendingAction,4
    mov statusText,offset msgOverwriteAsk
    ret
pickerSaveEmpty:
    mov overwriteAllowed,0
    call SaveChosenSlot
    ret
pickerEmpty:
    mov statusText,offset msgEmptySlot
    ret
pickerBlocked:
    mov statusText,offset msgSlotBlocked
    ret
pickerCancel:
    mov overwriteAllowed,0
    mov pickerOpen,0
    mov statusText,offset msgCancel
    ret
HandlePickerKey endp

; Encoded success prefix + lowercase save1..save6 label.
SetArchiveStatus proc near
    push ax
    push cx
    push si
    push di
    push es
    call GetSelectedSave
    push ds
    pop es
    cld
    mov di,offset archiveStatus
    call AppendText
    mov al,' '
    stosb
    mov si,offset slotLabel
    call AppendText
    xor al,al
    stosb
    mov statusText,offset archiveStatus
    pop es
    pop di
    pop si
    pop cx
    pop ax
    ret
SetArchiveStatus endp
