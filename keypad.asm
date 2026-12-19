; Assembled with 64TASS
;   64tass -c ~.asm -L ~.lst --intel-hex -o ~.hex
; or
;   64tass -c ~.asm -L ~.lst --s-record -o ~.hex 
; Put the above equates into an included file per peripheral or board

            .cpu    "w65c02"
; Assembled with 64TASS
;   64tass -c keypad.asm -L keypad.lst --intel-hex -o keypad.hex
        .INCLUDE "cpu_symbols.inc"

IO_BASE	        = 	$8000
DOT_LEDS        =  	IO_BASE+0	; 8 discrete un-inverted LED
KEY_IN          =   IO_BASE+1
COL_LATCH       =   IO_BASE+2   ; SPKR BRK D5 D4 D3 D2 D1 D0 = b7...b0.  BRK=0 triggers NMI on next instruction cycle!
SEG_LATCH       =   IO_BASE+3   ; 7 segment latch (d.cbafge = b7..b0)


*       =       $00

KEY_CODE        .byte ?
ADH             .byte ?                 ; (Display) Address byte high
ADL             .byte ?                 ; (Display) Address byte low
DAT             .byte ?                 ; (Display) lowest 2 digits (data value)
RANDL           .byte ?
RANDH           .byte ?
ROW_INDEX       .byte   ?               ; Valid rows are 0...5 for PC.0 to PC.5
LEDBMAP         .byte ?,?,?,?,?,?,?       ; Right to left segment patterns for 6 segment display.  One extra digit due to loop FIXME

*       =       $0300
START   SEI
        CLD
        LDX     #$FF
        TXS
        LDA     #$FF
        STA     KEY_CODE
        STA     DAT
STLP    LDA     RANDL
        STA     ADL
        LDA     RANDH
        STA     ADH
        JSR     KEYSCAN
        LDA     KEY_CODE
        STA     DAT                     ; store key value in DAT
STLP1   JSR     FILHEX
        JSR     DISPRAW
STLP3   JMP     STLP

; Display raw segment patterns in LEDBMAP to 6 digit display for a short period
; Must call repeatedly for stable display output.  Can interleave or integrate
; with keyboard scan, or be used stand-alone.
;
DISPRAW PHX
        PHY
        PHA
        LDA     #$00
        STA     ROW_INDEX
DISPN   LDA     #$FF
        STA     COL_LATCH
        LDX     ROW_INDEX
        LDA     LEDBMAP,X
        STA     SEG_LATCH
        LDA     ROW_TBL,X
        BEQ     DISPX
        STA     COL_LATCH
        LDY     #$FF
DISPDLY DEY
        BNE     DISPDLY
        INC     ROW_INDEX
        BNE     DISPN
DISPX   PLA
        PLY
        PLX
        RTS

; Keyscan only (could be combined with LED refresh)
; Return with carry set if key pressed, carry clear otherwise
; Return scan code if key pressed or $FF if no key is down
;
; Keycode returned in A (valid if C==1; will be $FF if C==0)
;  $FF          No key pressed
; $00-$0F       Numeric key '0'..'9', 'A'..'F' is pressed
; $10           AD(DR)  Address key
; $11           DA(TA)  Data key
; $12           + (plus) key
; $13           GO key
; $14           PC key
; $15           Intentionally never assigned as KIM-1 uses as no key pressed
; $16           - (minus) key
; $17           REG
; $18           INS
; $19           DEL
; $1A           STEP
; $1B           COPY
; $1C           REL
; $1D           DUMP
; $1E           LOAD
; $1F           TEST
; $20           MUTE
;
;
KEYSCAN PHX
        PHY
        LDA     #$FF
        STA     KEY_CODE
        LDA     #$00
        STA     ROW_INDEX       ; Start with rightmost keypad/display row (PC5)
KEYPN   INC     RANDL
        BNE     KEYPNT
        INC     RANDH
KEYPNT  LDX     ROW_INDEX
        LDA     ROW_TBL,X
        BEQ     KEYPX
        STA     COL_LATCH
KEYPN0  LDA     KEY_IN
        ORA     #$C0            ; Bits 6 and 7 are don't care
        CMP     #$FF
        BEQ     KEYNEXT         ; No key pressed!
        EOR     #$FF            ; Make key pressed column = 1
        LDY     #0
KEYPN1  INY
        LSR     A
        BNE     KEYPN1
        TYA                     ; Get column 0-5
        ASL     A               ; Make column MSB
        ASL     A
        ASL     A
        ASL     A
        ORA     ROW_INDEX       ; Get row
        TAX
        LDA     KIMMAP,X        ; Translate raw row+col value to KIM-1 c
KEYPN2  STA     KEY_CODE
        BNE     KEYPX           ; should always be taken
KEYNEXT INC     ROW_INDEX       ;
        BNE     KEYPN
KEYPX   PLY
        PLX
        LDA     KEY_CODE
        CMP     #$FF
        CLC     ; No key pressed if branch taken
        BEQ     KEYPX2  ; No key pressed
        SEC             ; Key pressed
KEYPX2  RTS

FILHEX  PHA
        PHX
        PHY
        LDY     #5      ; LEDBMAP[5]=LS nibble of data value, LEDBMAP[4] = MS nibble
        LDA     DAT
        JSR     FILBYT
        LDY     #3      ; LEDBMAP[3] is LSnibble of low address byte; LEDBMAP[2] is MS nibble of low address
        LDA     ADL
        JSR     FILBYT
        LDY     #1      ; LEDBMAP[1] is LSnibble of high address; LEDBMAP[0] is MS nibble of high address
        LDA     ADH
        JSR     FILBYT
        PLY
        PLX
        PLA
        RTS

        ; Take A=hex value to write and Y=position in LED bitmap to put LSnibble (Y) and MSnibble (Y-1)
        ; Note: routine destroys A, X, and Y.
FILBYT  PHA
        AND     #$0F
        TAX
        LDA     DIGIT_TBL,X
        STA     LEDBMAP,Y
        DEY
        PLA
        LSR     A
        LSR     A
        LSR     A
        LSR     A
        TAX
        LDA     DIGIT_TBL,X
        STA     LEDBMAP,Y
        RTS




ROW_TBL
        .TEXT $9F,$AF,$B7,$BB,$BD,$BE,$00       ; Bit patterns to excite 6 LED cathodes (0=grounded = digit selected)
                                                ; From rightmost (most significant) to leftmost (least significant) digit
                                                ; avoid activating single-step NMI by not setting bit 6
DIGIT_TBL
        .TEXT $BD,$30,$9B,$BA,$36,$AE,$AF,$38,$BF,$BE,$3F,$A7,$8D,$B3,$8F,$0F   ; 0..F 7-segment codes

; Retain KIM-1 mappings for keys $00-$15, $15 is unassigned as it's used for no key in some KIM-1 software
; $FF = no key pressed.
KIMMAP: .TEXT   $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF          ;       $00-$07
        .TEXT   $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF          ;       $08-$0F
        .TEXT   $1F, $20, $00, $01, $02, $03, $FF, $FF          ;       $10-$17 TEST MUTE 0 1 2 3 ..
        .TEXT   $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF          ;       $18-$1F
        .TEXT   $16, $14, $04, $05, $06, $07, $FF, $FF          ;       $20-$27 - PC 4 5 6 7 . .
        .TEXT   $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF          ;       $28-$2F
        .TEXT   $11, $17, $08, $09, $0A, $0B, $FF, $FF          ;       $30-$37 DA(TA) REG 8 9 A B . .
        .TEXT   $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF          ;       $38-$3F
        .TEXT   $12, $10, $0C, $0D, $0E, $0F, $FF, $FF          ;       $40-$47 + AD(DR) C D E F . .
        .TEXT   $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF          ;       $48-$4F
        .TEXT   $18, $19, $13, $1A, $FF, $FF, $FF, $FF          ;       $50-$57 INS DEL GO STEP . . . .
        .TEXT   $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF          ;       $58-$5F
        .TEXT   $1B, $1C, $1D, $1E, $FF, $FF, $FF, $FF          ;       $60-$67 COPY REL DUMP LOAD . . . .
