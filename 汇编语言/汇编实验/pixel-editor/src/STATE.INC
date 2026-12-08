; Shared application state. The first three arrays must remain contiguous.
CANVAS_SIZE EQU 256
canvas       db CANVAS_SIZE dup(0)
savedPixels  db CANVAS_SIZE dup(0)
undoPixels   db CANVAS_SIZE dup(0)
cursorX      db 0
cursorY      db 0
brushColor   db 4
dirty        db 0
undoValid    db 0

nativeHeader db 'PXL1',16,16,0,0
fileName     db 'SAVE1.PIX',0
exportName   db 'SPRITE.INC',0
activeFile   dw offset fileName
fileHandle   dw 0
loadBuffer   db 265 dup(0)
exportBuffer db 2048 dup(0)
hexDigits    db '0123456789ABCDEF'
exportHeader db '; Pixel Studio / VGA color indices, row-major',13,10
             db 'SPRITE_WIDTH EQU 16',13,10
             db 'SPRITE_HEIGHT EQU 16',13,10
             db 'sprite_pixels LABEL BYTE',13,10,0
exportRow    db '    DB ',0

; Exactly six fixed slots. A DOS filename occupies nine bytes plus NUL.
SLOT_COUNT EQU 6
SAVE_PATH_SIZE EQU 10
lastSavePath db SAVE_PATH_SIZE dup(0)
selectedPath db 'SAVE1.PIX',0
loadedSavePath db SAVE_PATH_SIZE dup(0)
slotTempPath db 'SAVE1.TMP',0
slotBackupPath db 'SAVE1.BAK',0
slotLabel db 'save1',0
slotRowLabel db 'save1',0
saveCount dw SLOT_COUNT
selectedSave dw 0
pickerOpen db 0
pickerMode db 0                  ; 0 load, 1 save
slotState db SLOT_COUNT dup(0)    ; 0 empty, 1 occupied, 2 unavailable
slotGuard db 0a5h
slotHadFile db 0
backupMade db 0
overwriteAllowed db 0           ; one-shot authorization from Y confirmation
archiveStatus db 96 dup(0)
counterText db 16 dup(0)
scanFailed db 0
