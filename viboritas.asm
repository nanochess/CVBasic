	; CVBasic compiler v0.9.3 Dec/06/2026
	; Command: ./cvbasic examples/viboritas.bas viboritas.asm 
	; Created: Sun Dec  6 16:19:34 2026

COLECO:	equ 1
SG1000:	equ 0
MSX:	equ 0
FM_SUPPORT:	equ 0
SGM:	equ 0
SVI:	equ 0
SORD:	equ 0
MEMOTECH:	equ 0
EINSTEIN:	equ 0
CPM:	equ 0
PENCIL:	equ 0
PV2000:	equ 0
TI99:	equ 0
NABU:	equ 0
SMS:	equ 0
GAMEGEAR:	equ 0

CVBASIC_MUSIC_PLAYER:	equ 0
CVBASIC_COMPRESSION:	equ 0
CVBASIC_BANK_SWITCHING:	equ 0
CVBASIC_BANK_ROM_SIZE:	equ 0
COLECO_SPINNER:	equ 0

BASE_RAM:	equ $7000	; Base of RAM
RAM_SIZE:	equ $0400	; RAM size
STACK:	equ $7400	; Base stack pointer
VDP:	equ $be	; VDP port (write)
VDPR:	equ $be	; VDP port (read)
PSG:	equ $ff	; PSG port (write)
	; Used modules.
MODULE_SN76489:	equ 1
MODULE_KEYPAD:	equ 0
MODULE_MUL16:	equ 1
MODULE_DIV16:	equ 1
MODULE_DIV16S:	equ 0
MODULE_MOD16S:	equ 0
MODULE_SGN16:	equ 0
MODULE_RANDOM:	equ 1
MODULE_MODE_1:	equ 0
MODULE_MODE_2:	equ 0
MODULE_PRINT_NUMBER:	equ 1
MODULE_PRINT_CHAR:	equ 1
MODULE_CPYBLK:	equ 0
MODULE_DEFINE_CHAR:	equ 1
MODULE_DEFINE_COLOR:	equ 1
MODULE_DEFINE_SPRITE:	equ 1
MODULE_UPDATE_SPRITE:	equ 1

	;
	; CVBasic prologue (BASIC compiler for Colecovision and other consoles)
	;
	; by Oscar Toledo G.
	; https://nanochess.org/
	;
	; Creation date: Feb/27/2024.
	; Revision date: Feb/29/2024. Turns off sound. Now it reads the controllers.
	;                             Added 16-bit multiply, division, modulo, and abs.
	;                             Added random generator. Added sound routines.
	; Revision date: Mar/03/2024. Removed fname directive to use gasm80.
	; Revision date: Mar/05/2024. Added support for Sega SG1000.
	; Revision date: Mar/06/2024. Added ENASCR, DISSCR, and CPYBLK.
	; Revision date: Mar/08/2024. Added modes 0, 1 and 2.
	; Revision date: Mar/12/2024. Added support for MSX.
	; Revision date: Mar/14/2024. Added _sgn16.
	; Revision date: Mar/15/2024. Added upper 16k enable for MSX.
	; Revision date: Apr/11/2024. Added support for formatting numbers. Added
	;                             support for Super Game Module.
	; Revision date: Apr/13/2024. Saved bytes in SG-1000 ROMs. Faster LDIRVM.
	;                             Shorter mode setting subroutines.
	; Revision date: Apr/26/2024. Interruption handler saves current bank.
	; Revision date: Apr/27/2024. Music player now supports bank switching.
	; Revision date: May/17/2024. Added delay for SG1000 and SC3000 controller
	;                             support with keyboard (code by SiRioKD)
	; Revision date: Jun/04/2024. SGM supported deleted NTSC flag.
	; Revision date: Jun/07/2024. Keys 0-9, = and - emulate keypad in MSX.
	; Revision date: Jun/17/2024. Added SVI-328 support.
	; Revision date: Aug/01/2024. Added Sord M5 support.
	; Revision date: Aug/02/2024. PSG label now defined by CVBasic. Added Memotech
	;                             support.
	; Revision date: Aug/08/2024. Added Soundic/Hanimex Pencil II support.
	; Revision date: Aug/15/2024. Added support for Tatung Einstein. Added support
	;                             for Casio PV-2000.
	; Revision date: Aug/21/2024. Added keypad support for Memotech, Tatung Einstein,
	;                             and Casio PV-2000.
	; Revision date: Aug/30/2024. Changed mode bit to bit 3 (avoids collision
	;                             with flicker flag).
	; Revision date: Oct/15/2024. Added LDIRMV. Solved bug where asterisk and number
	;                             keys values were inverted.
	; Revision date: Nov/12/2024. Saves the VDP status.
	; Revision date: Feb/05/2026. Added support for spinners and roller controller
	;                             (Colecovision).
	; Revision date: Feb/09/2026. Added support for palette in MSX2.
	; Revision date: Feb/10/2026. Added support for sprites in MSX2 and 64K VRAM
	;                             access.
	; Revision date: Feb/26/2026. Faster CPYBLK, LDIRVM3, and FILVRM.
	; Revision date: Mar/09/2026. Corrections on joystick read for MSX.
	; Revision date: May/30/2026. Modified CLS and DEFINE SPRITE for MSX2
	;                             extended video modes.
	; Revision date: Jun/14/2026. Corrected bug in SMS button handling for
	;                             second controller. Alternate frame wait
	;                             routine when Colecovision used with
	;                             spinner.
	; Revision date: Aug/24/2026. Corrected LDIRMV for SVI-318/328 because
	;                             separated read port for VDP.
	; Revision date: Nov/02/2026. Added conditional compilation of certain
	;                             modules that can remain unused for some
	;                             applications or games. Added support for
	;                             Sega Game Gear palette.
	; Revision date: Dec/02/2026. Sega Master System allows 255 tiles for
	;                             width and stride width in CPYBLK.
	; Revision date: Dec/03/2026. Faster VRAM update for Sega Master System.
	;

	;
	; Resources:
	; * Z80 instructions timing: https://map.grauw.nl/resources/z80instr.php
	;   * Use the Timing Z80+M1 for MSX and Colecovision (both insert one
	;     wait state in each M1 cycle)
	;
	; Technical requirements:
	; * Minimum of 28 cycles between VDP writes for 3.58 mhz. systems.
	; * Minimum of 31 cycles between VDP writes for 4.00 mhz. systems.
	; * For SMS minimum of 28 cycles between VDP writes (3.58 mhz)
	; * For MSX2 (V9938) minimum of 23 cycles between VDP writes (3.58 mhz)
	;
	; Dependances:
	; * LDIRVM, assumed to keep DE unchanged (target VRAM address)
	;   * For speed. Required by CPYBLK and LDIRVM3.
	;

    if COLECO+SG1000+SMS
JOYSEL:	equ $c0
KEYSEL:	equ $80

JOY1:   equ $fc-$20*(SG1000+SMS)
JOY2:   equ $ff-$22*(SG1000+SMS)
    endif

    if COLECO
	org $8000
      if PENCIL
        db "COPYRIGHT SOUNDIC"
	jp START
	jp nmi_handler
	jp 0	; rst $08
	jp 0	; rst $10
	jp 0	; rst $18
	jp 0	; rst $20
	jp 0	; rst $28
	jp 0	; rst $30
	jp 0	; rst $38
	dw $0000
	dw $0000
	dw $0000
	dw $0000
	db "CVBASIC!POWERED BY!2024!"
      else
	db $55,$aa
	dw 0
	dw 0
	dw 0
	dw 0
	dw START

      if COLECO_SPINNER
	jp wait
      else
	jp 0	; rst $08
      endif
	jp 0	; rst $10
	jp 0	; rst $18
	jp 0	; rst $20
	jp 0	; rst $28
	jp 0	; rst $30
      if COLECO_SPINNER
        jp spinner_handler
      else
	jp 0	; rst $38
      endif
	jp nmi_handler

      if COLECO_SPINNER
spinner_handler:
	PUSH AF
	PUSH HL
	LD A,$FF
	LD (spinner_data),A
	OUT (JOYSEL),A
	PUSH AF
	POP AF
	LD HL,spinner_data+1
	IN A,(JOY1)
	BIT 4,A
	JR NZ,.1
	BIT 5,A
	JR NZ,$+4
	INC (HL)
	DB $3E
	DEC (HL)
.1:	INC HL
	IN A,(JOY2)
	BIT 4,A
	JR NZ,.2
	BIT 5,A
	JR NZ,$+4
	INC (HL)
	DB $3E
	DEC (HL)
.2:	POP HL
	POP AF
	EI
	RETI
      endif
      endif
    endif
    if SG1000+SMS+SVI
	org $0000
	di
	ld sp,STACK
	jp START
	db $ff
	jp 0
	db $ff,$ff,$ff,$ff,$ff
	jp 0
	db $ff,$ff,$ff,$ff,$ff
	jp 0
	db $ff,$ff,$ff,$ff,$ff
	jp 0
	db $ff,$ff,$ff,$ff,$ff
	jp 0
	db $ff,$ff,$ff,$ff,$ff
	jp 0
	db $ff,$ff,$ff,$ff,$ff
	jp nmi_handler	; It should be called int_handler.
    endif
    if MSX
	ORG $4000
	db "AB"
	dw START
	dw $0000
	dw $0000
	dw $0000
	dw $0000

WRTPSG:	equ $0093
RDPSG:	equ $0096

    endif
    if SORD
	ORG $2000
	db $02		; Avoid checking $4000
	dw START	; Start address.
	dw $002e	; Prestart address (just point to RET in BIOS).
    endif
    if PV2000
	ORG $C000
	jp START
    endif

    if MEMOTECH
      if CPM
	org $0100
      else
	org $40fc
	dw rom_start
	dw rom_end-rom_start
      endif
rom_start:
	jp START
	db 0,0,0,0,0
	dw nmi_handler
	dw null_vector
	dw null_vector
	dw rom_start

null_vector:
	ei
	reti
    endif
    if EINSTEIN
	org $0100
rom_start:
	jp START
	db 0,0,0,0,0
	dw $0000
	dw $0000
	dw $0000
	dw $0000
    endif
    if NABU
      if CPM
	org $0100
      else
	org $140d
      endif
	nop
	nop
	nop
	jp START
        times $100-($&255) db $ff
nabu_int:
	dw null_vector
	dw null_vector
	dw keyboard_handler
	dw nmi_handler
	dw null_vector
	dw null_vector
	dw null_vector
	dw null_vector

null_vector:
	ei
	reti
    endif

    if SVI
WRTPSG:	
	out ($88),a
	push af
	ld a,e
	out ($8c),a
	pop af
	ret

RDPSG:
	out ($88),a
	push af
	pop af
	in a,($90)
	ret
    endif

    if EINSTEIN
WRTPSG:	
	out ($02),a
	push af
	ld a,e
	out ($03),a
	pop af
	ret

RDPSG:
	out ($02),a
	push af
	pop af
	in a,($02)
	ret
    endif

    if NABU
WRTPSG:	
	out ($41),a
	push af
	ld a,e
	out ($40),a
	pop af
	ret

RDPSG:
	out ($41),a
	push af
	pop af
	in a,($40)
	ret
    endif

    if PV2000
	; The Casio PV2000 has the VDP ports mapped into main memory (MREQ)
WRTVDP:
	ld a,b
	ld (VDP+1),a
	ld a,c
	or $80
	ld (VDP+1),a
	ret

SETWRT:
	ld a,l
	ld (VDP+1),a
	ld a,h
	or $40
	ld (VDP+1),a
	ret

SETRD:
	ld a,l
	ld (VDP+1),a
	ld a,h
        and $3f
	ld (VDP+1),a
	ret

WRTVRM:
	push af
	call SETWRT
	pop af
	ld (VDP),a
	ret

RDVRM:
        push af
        call SETRD
        pop af
        ex (sp),hl
        ex (sp),hl
        ld a,(VDP)
        ret

FILVRM:
	push af
	call SETWRT
	pop af
	dec bc		; T-states (normal / M1)
	inc c
	inc b
.1:	ld (VDP),a	; 13 14
	dec c		;  4  5
	jr nz,.1	; 12 13
			; -- --
			; 29 32
	djnz .1
	ret

LDIRMV:
	ex de,hl
	call SETRD
	ex (sp),hl
	ex (sp),hl
.1:
	ld a,(VDP)
	ld (de),a
	inc de
	dec bc
	ld a,b
	or c
	jp nz,.1
	ret

LDIRVM:
        EX DE,HL
        CALL SETWRT
        EX DE,HL
        DEC BC
        INC C
        LD A,B
        LD B,C
        INC A
	LD C,A
.1:
	LD A,(HL)	;  7  8
	LD (VDP),A	; 13 14
	INC HL		;  6  7
	DJNZ .1		; 13 14
        DEC C		;  4  5
        JP NZ,.1	; 10 11
        RET
    else
	; Normal platforms with VDP connected via ports (IORQ)
WRTVDP:
      if COLECO_SPINNER
	di
      endif
	ld a,b
	out (VDP+1),a
	ld a,c
	or $80
	out (VDP+1),a
      if COLECO_SPINNER
	ei
      endif
	ret

SETWRT:
      if COLECO_SPINNER
	di
      endif
    if MSX&2
	ld a,h
	rlca
	rlca
	and 3
	out (VDP+1),a
	ld a,$8e
	out (VDP+1),a
	ld a,l
	out (VDP+1),a
	ld a,h
	and $3f
	or $40
	out (VDP+1),a
    else
	ld a,l
	out (VDP+1),a
	ld a,h
	or $40
	out (VDP+1),a
    endif
      if COLECO_SPINNER
	ei
      endif
	ret

SETRD:
      if COLECO_SPINNER
	di
      endif
    if MSX&2
	ld a,h
	rlca
	rlca
	and 3
	out (VDP+1),a
	ld a,$8e
	out (VDP+1),a
    endif
	ld a,l
	out (VDP+1),a
	ld a,h
        and $3f
	out (VDP+1),a
      if COLECO_SPINNER
	ei
      endif
	ret

WRTVRM:
	push af
	call SETWRT
	pop af
	out (VDP),a
	ret

    if SG1000+SMS
	db $ff,$ff,$ff,$ff,$ff,$ff,$ff,$ff

	; Located at $0066
	push bc
	push de
	push hl
	push af
	pop af
	pop hl
	pop de
	pop bc
	ei		; NMI handler (pause button)
	retn
    endif

RDVRM:
        push af
        call SETRD
        pop af
        ex (sp),hl
        ex (sp),hl
        in a,(VDPR)
        ret

FILVRM:
	push af
	call SETWRT
	pop af
	dec bc		; T-states (normal / M1)
	inc c
	inc b
    if MSX+COLECO
.1:	out (VDP),a	; 12
	dec c		;  5
	jp nz,.1	; 11
			; --
			; 28
    else
.1:	out (VDP),a	; 11 12
	nop		;  4  5
	dec c		;  4  5
	jr nz,.1	; 12 13
			; -- --
			; 31 35
    endif
	djnz .1
	ret

LDIRMV:
	ex de,hl
	call SETRD
	ex (sp),hl
	ex (sp),hl
.1:
	in a,(VDPR)
	ld (de),a
    if SORD+SMS
	nop	
    endif
    if SG1000+MEMOTECH+EINSTEIN
	nop	; SG1000 is 3.58 mhz, but SC3000 is 4 mhz.
	nop
    endif
	inc de
	dec bc
	ld a,b
	or c
	jp nz,.1
	ret

LDIRVM:
        ex de,hl
        call SETWRT
        ex de,hl
        dec bc
        inc c
        ld a,b
        ld b,c
        inc a
        ld c,VDP
.1:
  if MSX&2
        otir	; 23 cycles per byte.
  else
    if SORD
	nop	
    endif
    if SG1000+MEMOTECH+EINSTEIN
	nop	; SG1000 is 3.58 mhz, but SC3000 is 4 mhz.
	nop
    endif
	outi		; 18 (16 SMS)
        jp nz,.1	; 11 (10 SMS)
  endif
        dec a
        jp nz,.1
        ret
    endif

    if SMS
    else
LDIRVM3:
	call .1
	call .1
.1:	push hl
	push bc
	call LDIRVM
	pop bc
	ld a,d
	add a,8
	ld d,a
	pop hl
	ret
    endif

	; Fill big buffers in 256-byte increments to avoid music pauses.
FILVRM2:
	push af
	push bc
	push hl
	call nmi_off
	call FILVRM
	call nmi_on
	pop hl
	pop bc
	pop af
	inc h
	dec b
	jp nz,FILVRM2
	ret

DISSCR:
	call nmi_off
	ld bc,$a201
	call WRTVDP
	jp nmi_on

ENASCR:
	call nmi_off
	ld bc,$e201
	call WRTVDP
	jp nmi_on

    if MODULE_CPYBLK
CPYBLK:
	pop hl
	ex af,af'	; Stride width into a'
	pop bc		; Height.
	pop af
	ld c,a		; Width.
	ex af,af'
	sub c		; Subtract from stride width.
	ex af,af'
	pop de
	ex (sp),hl
	call nmi_off
.1:	push bc
	ld b,0
    if SMS
	sla c
	rl b
    endif
	call LDIRVM
	ex de,hl
    if SMS
	ld bc,$0040
    else
	ld bc,$0020
    endif
	add hl,bc
	ex de,hl
	ex af,af'
	ld c,a
	ld b,0
	add hl,bc
    if SMS
	add hl,bc
    endif
	ex af,af'
	pop bc
	djnz .1
	jp nmi_on
    endif

nmi_off:
    if COLECO+PV2000
	push hl
	ld hl,mode
	set 0,(hl)
	pop hl
    endif
    if SG1000+SMS+MSX+SVI+SORD+MEMOTECH+NABU
        di
    endif
	ret

nmi_on:
    if COLECO+PV2000
	push af
	push hl
	ld hl,mode
	res 0,(hl)
	nop
	bit 1,(hl)
	jp nz,nmi_handler.0
	pop hl
	pop af
    endif
    if SG1000+SMS+MSX+SVI+SORD+MEMOTECH+NABU
        ei
    endif
	ret

    if COLECO
      if MODULE_KEYPAD
keypad_table:
        db $0f,$08,$04,$05,$0c,$07,$0b,$02
        db $0d,$0a,$00,$09,$03,$01,$06,$0f
      endif
    endif

cls:
    if SMS
	ld hl,$3800
	ld (cursor),hl
	di
	call SETWRT
.1:	ld a,$20	;  7
	out (VDP),a	; 11
	inc hl		;  6
	inc hl		;  6
	ld a,$00	;  7
	out (VDP),a	; 11
	ld a,h		;  4 
	cp $3e		;  7
	jp nz,.1	; 10
	ei
	ret
    else
      if MSX&2
	ld a,(mode)
	and $20
	jr z,.2
	ld hl,$0000
	ld (cursor),hl
	ld bc,(cls_size)
	ld a,(msx2_mode)
	cp 2
	jp z,FILVRM2
	dec a
	ld a,(msx2_bk_color)
	jp z,.3
	; Extend 4-bit color to 8-bit.
	ld b,a
	rlca
	rlca
	rlca
	rlca
	or b
	jp FILVRM2
	; Extend 2-bit color to 8-bit.
.3:
	and $03
	ld b,a
	rlca
	rlca
	or b
	ld b,a
	rlca
	rlca
	rlca
	rlca
	or b
	ret
.2:
      endif
	ld hl,$1800
	ld (cursor),hl
	ld bc,$0300
	ld a,$20
	call nmi_off
	call FILVRM
	jp nmi_on
    endif

print_string:
	ld c,a
	ld b,0
	ld de,(cursor)
    if SMS
	ld a,d
	and $07
	or $38
	ld d,a
    else
	ld a,d
	and $07
	or $18
	ld d,a
    endif
	push de
	push bc
	call nmi_off
    if SMS
	ex de,hl
.1:	ld a,(de)
	call WRTVRM
	inc de
	inc hl
	xor a
	call WRTVRM
	inc hl
	dec bc
	ld a,b
	or c
	jp nz,.1
    else
	call LDIRVM
    endif
	call nmi_on
	pop bc
	pop hl
	add hl,bc
    if SMS
        add hl,bc
    endif
	ld (cursor),hl
	ret

    if MODULE_PRINT_NUMBER
print_number:
	ld b,0
	call nmi_off
print_number5:
	ld de,10000
	call print_digit
print_number4:
	ld de,1000
	call print_digit
print_number3:
	ld de,100
	call print_digit
print_number2:
	ld de,10
	call print_digit
print_number1:
	ld de,1
	ld b,e
	call print_digit
	jp nmi_on

print_digit:
	ld a,$2f
	or a
.2:	inc a
	sbc hl,de
	jp nc,.2
	add hl,de
	cp $30
	jr nz,.3
	ld a,b
	or a
	ret z
	dec a
	jr z,.4
	ld a,c
	jr print_char
.4:
	ld a,$30
.3:	ld b,1
    endif

    if MODULE_PRINT_CHAR
print_char:
	push hl
	ld hl,(cursor)
	ex af,af'
	ld a,h
	and $07
    if SMS
	or $38
    else
	or $18
    endif
	ld h,a
	ex af,af'
	call WRTVRM
	inc hl
    if SMS
	xor a
	call WRTVRM
	inc hl
    endif
	ld (cursor),hl
	pop hl
	ret
    endif

    if MODULE_DEFINE_CHAR
	; Support routine for DEFINE CHAR.
define_char:
	ex de,hl
	ld l,a
	ld h,0
	add hl,hl	; x2
	add hl,hl	; x4
	add hl,hl	; x8
    if SMS
	add hl,hl	; x16
	add hl,hl	; x32
    endif
	ld c,l
	ld b,h
	pop af
	pop hl
	push af
	add hl,hl	; x2
	add hl,hl	; x4
	add hl,hl	; x8
    if SMS
	add hl,hl	; x16
	add hl,hl	; x32
    endif
	ex de,hl
    if SMS
	di
	call LDIRVM
	ei
	ret
    else
	call nmi_off
	ld a,(mode)
	and 8
	jr nz,.1
	call LDIRVM3
	jp nmi_on
	
.1:	call LDIRVM
	jp nmi_on
    endif
    endif

    if MODULE_DEFINE_COLOR
	; Support routine for DEFINE COLOR.
define_color:
    if SMS
	ret
    else
	ex de,hl
	ld l,a
	ld h,0
	add hl,hl	; x2
	add hl,hl	; x4
	add hl,hl	; x8
	ld c,l
	ld b,h
	pop af
	pop hl
	push af
	add hl,hl	; x2
	add hl,hl	; x4
	add hl,hl	; x8
	ex de,hl
	set 5,d
	call nmi_off
	call LDIRVM3
	jp nmi_on
    endif
    endif

    if MODULE_DEFINE_SPRITE
	; Support routine for DEFINE SPRITE.
define_sprite:
	ex de,hl
	ld l,a
	ld h,0
	add hl,hl	; x2
	add hl,hl	; x4
	add hl,hl	; x8
	add hl,hl	; x16
	add hl,hl	; x32
    if SMS
	add hl,hl	; x64
    endif
	ld c,l
	ld b,h
	pop af
	pop hl
	push af
	add hl,hl	; x2
	add hl,hl	; x4
    if SMS
	set 1,h
    else
      if MSX&2
	ld a,(mode)
	and $20		; Extended video modes?
	ld h,$07	; $3800 for MODE 0-4.
	jr z,$+4	; No, jump.
	ld h,$1c	; $f000 for MODE 5-8.
      else
	ld h,$07
      endif
    endif
	add hl,hl	; x8
	add hl,hl	; x16
	add hl,hl	; x32
    if SMS
	add hl,hl	; x64
    endif
	ex de,hl
	call nmi_off
	call LDIRVM
	jp nmi_on
    endif

    if MODULE_UPDATE_SPRITE
update_sprite:
    if SMS
	pop hl		; Pop return address.
	pop de		; 3th. argument in D (Y-coordinate)
	ld e,a		; 4th. argument in E (frame)
	pop bc		; 2nd. argument in B (X-coordinate)
	pop af		; 1st. argument in A (sprite number)
	push hl		; Push return address.
	and $3f
	ld l,a
	ld h,sprites>>8
	ld (hl),b
	add a,h		; It depends on h = $c0.
	add a,a
	ld l,a
	ld (hl),d
	inc l
	ld (hl),e
    else
	pop bc
	ld (sprite_data+3),a
	pop af
	ld (sprite_data+2),a
	pop af
	ld (sprite_data+1),a
	pop af
	ld (sprite_data),a
	pop af
	; A = Sprite number
	push bc
	ld d,sprites>>8
	add a,a
	add a,a
    if SORD
	or $80
    endif
	ld e,a
	ld hl,sprite_data
	ldi
	ldi
	ldi
	ldi
    endif
	ret
    endif

    if MODULE_MUL16
	;
	; Fast 16-bit multiplication by Oscar Toledo G.
	; Input:
	;  HL = Operand 1.
	;  DE = Operand 2.
	; Output:
	;  HL = HL x DE.
	;
	; This is a trick I've discovered.
	; 1. The smallest operand goes into DE.
	;    The biggest operand goes into BC.
	;    HL becomes zero.
	; 2. If D is non-zero, calculate H = D x C with 8-bit arithmetic.
	;    B can be ignored as this routine doesn't generate a 24-bit result.
	; 3. Calculate HL = HL + E x BC with early exit as it shifts E to the right.
	;
_mul16:
	or a		; 5
	sbc hl,de	; 17
	add hl,de	; 12
	jr nc,$+3	; 13/8
	ex de,hl	; 5 Smallest operand in DE.

	ld b,h		; 5
	ld c,l		; 5
	ld hl,0		; 11
	ld a,d
	or a		; High-byte is zero?
	jp z,.2		; Yes, jump.
	xor a		; 5
	sla d		; 10
	jp nc,$+4	; 11
	add a,c		; 5
	add a,a		; 5
	sla d		; 10
	jp nc,$+4	; 11
	add a,c		; 5
	add a,a		; 5
	sla d		; 10
	jp nc,$+4	; 11
	add a,c		; 5
	add a,a		; 5
	sla d		; 10
	jp nc,$+4	; 11
	add a,c		; 5
	add a,a		; 5
	sla d		; 10
	jp nc,$+4	; 11
	add a,c		; 5
	add a,a		; 5
	sla d		; 10
	jp nc,$+4	; 11
	add a,c		; 5
	add a,a		; 5
	sla d		; 10
	jp nc,$+4	; 11
	add a,c		; 5
	add a,a		; 5
	sla d		; 10
	jp nc,$+4	; 11
	add a,c		; 5
	ld h,a		; 5
.2:			;
.3:	srl e		; 10
	jp nc,$+4	; 11
	add hl,bc	; 12
	ret z		; 6/12
	sla c		; 10
	rl b		; 10
	srl e		; 10
	jp nc,$+4	; 11
	add hl,bc	; 12
	ret z		; 6/12
	sla c		; 10
	rl b		; 10
	jp .3		; 11
   endif

   if MODULE_MOD16S
	; 16-bit signed modulo.
	; hl = hl % de
_mod16s:
	ld a,h
	or a
	push af
	bit 7,h
	call nz,_neg16
	ex de,hl
	bit 7,h
	call nz,_neg16
	ex de,hl
	call _mod16
	pop af
	ret p
	jp _neg16
    endif

    if MODULE_DIV16S
	; 16-bit signed division.
	; hl = hl / de
_div16s:
	ld a,h
	xor d
	push af
	bit 7,h
	call nz,_neg16
	ex de,hl
	bit 7,h
	call nz,_neg16
	ex de,hl
	call _div16
	pop af
	ret p
	jp _neg16
    endif

_abs16:
	bit 7,h
	ret z
_neg16:
	ld a,h
	cpl
	ld h,a
	ld a,l
	cpl
	ld l,a
	inc hl
	ret

    if MODULE_DIV16
	; Fast 16-bit division.
	; hl = hl / de
_div16:
	call _mod16
	rl c
	rl b
	ld h,b
	ld l,c
	ret

	; Fast 16-bit modulo.
_mod16:
	ld b,h
	ld c,l
	ld hl,0

	; Save cycles if top byte is zero.
	ld a,b
	or a
	ld a,8
	jr nz,.1
	rrca
	ld b,c
	ld c,0
.1:
	rl c
	rl b
	adc hl,hl
	sbc hl,de
	jp nc,$+4
	add hl,de
	ccf

	rl c
	rl b
	adc hl,hl
	sbc hl,de
	jp nc,$+4
	add hl,de
	ccf

	dec a
	jp nz,.1
	ret
    endif

    if MODULE_SGN16
_sgn16:
	ld a,h
	or l
	ret z
	bit 7,h
	ld hl,$ffff
	ret nz
	inc hl
	inc hl
	ret
    endif

    if MODULE_RANDOM
	; Random number generator.
	; From my game Mecha Eight.
random:
        ld hl,(lfsr)
        ld a,h
        or l
        jr nz,.0
        ld hl,$7811
.0:     ld a,h
        and $80
        ld b,a
        ld a,h
        and $02
        rrca
        rrca
        xor b
        ld b,a
        ld a,h
        and $01
        rrca
        xor b
        ld b,a
        ld a,l
        and $20
        rlca
        rlca
        xor b
        rlca
        rr h
        rr l
        ld (lfsr),hl
        ret
    endif

    if MODULE_SN76489
sn76489_freq:
    if COLECO+SG1000+SMS+SORD+MEMOTECH+PV2000
	ld b,a
	ld a,l
	and $0f
	or b
	out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
	add hl,hl
	add hl,hl
	add hl,hl
	add hl,hl
	ld a,h
	and $3f
	out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
    endif
	ret

sn76489_vol:
    if COLECO+SG1000+SMS+SORD+MEMOTECH+PV2000
	cpl
	and $0f
	or b
	out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
    endif
	ret

sn76489_control:
    if COLECO+SG1000+SMS+SORD+MEMOTECH+PV2000
	and $0f
	or $e0
	out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
    endif
	ret
    endif

ay3_reg:
    if COLECO
	push af
	ld a,b
	out ($50),a
	pop af
	out ($51),a
	ret
    endif
    if SG1000+SORD+SMS+MEMOTECH+PV2000
        ret
    endif
    if MSX+SVI+EINSTEIN+NABU
	ld e,a
	ld a,b
	jp WRTPSG
    endif

ay3_freq:
    if COLECO
	out ($50),a
	push af
	ld a,l
	out ($51),a
	pop af
	inc a
	out ($50),a
	push af
	ld a,h
	and $0f
	out ($51),a
	pop af
	ret
    endif
    if SG1000+SMS+SORD+MEMOTECH+PV2000
	ret
    endif
    if MSX+SVI+EINSTEIN+NABU
	ld e,l
	call WRTPSG
	ld e,h
	inc a
	jp WRTPSG
    endif

    if SG1000+SMS+SVI+SORD+MEMOTECH+EINSTEIN+PV2000+NABU
	; Required for SG1000 and Sega Master System as both don't have a BIOS
	; Required for SVI because we don't have access to BIOS in cartridge.
	; Required for Sord M5 because it doesn't provide an ASCII charset.
	; Required for Memotech/Einstein because CP/M uses the memory.
        ; My personal font for TMS9928.
        ;
        ; Patterned after the TMS9928 programming manual 6x8 letters
        ; with better lowercase letters, also I made a proper
        ; AT sign.
        ;
font_bitmaps:
        db $00,$00,$00,$00,$00,$00,$00,$00      ; $20 space
        db $20,$20,$20,$20,$20,$00,$20,$00      ; $21 !
        db $50,$50,$50,$00,$00,$00,$00,$00      ; $22 "
        db $50,$50,$f8,$50,$f8,$50,$50,$00      ; $23 #
        db $20,$78,$a0,$70,$28,$f0,$20,$00      ; $24 $
        db $c0,$c8,$10,$20,$40,$98,$18,$00      ; $25 %
        db $40,$a0,$40,$a0,$a8,$90,$68,$00      ; $26 &
        db $60,$20,$40,$00,$00,$00,$00,$00      ; $27 '
        db $10,$20,$40,$40,$40,$20,$10,$00      ; $28 (
        db $40,$20,$10,$10,$10,$20,$40,$00      ; $29 )
        db $00,$a8,$70,$20,$70,$a8,$00,$00      ; $2a *
        db $00,$20,$20,$f8,$20,$20,$00,$00      ; $2b +
        db $00,$00,$00,$00,$00,$60,$20,$40      ; $2c ,
        db $00,$00,$00,$fc,$00,$00,$00,$00      ; $2d -
        db $00,$00,$00,$00,$00,$00,$60,$00      ; $2e .
        db $00,$08,$10,$20,$40,$80,$00,$00      ; $2f /
        db $70,$88,$98,$a8,$c8,$88,$70,$00      ; $30 0
        db $20,$60,$20,$20,$20,$20,$f8,$00      ; $31 1
        db $70,$88,$08,$10,$60,$80,$f8,$00      ; $32 2
        db $70,$88,$08,$30,$08,$88,$70,$00      ; $33 3
        db $30,$50,$90,$90,$f8,$10,$10,$00      ; $34 4
        db $f8,$80,$f0,$08,$08,$08,$f0,$00      ; $35 5
        db $30,$40,$80,$f0,$88,$88,$70,$00      ; $36 6
        db $f8,$08,$10,$20,$20,$20,$20,$00      ; $37 7
        db $70,$88,$88,$70,$88,$88,$70,$00      ; $38 8
        db $70,$88,$88,$78,$08,$10,$60,$00      ; $39 9
        db $00,$00,$00,$60,$00,$60,$00,$00      ; $3a :
        db $00,$00,$00,$60,$00,$60,$20,$40      ; $3b ;
        db $10,$20,$40,$80,$40,$20,$10,$00      ; $3c <
        db $00,$00,$f8,$00,$f8,$00,$00,$00      ; $3d =
        db $08,$04,$02,$01,$02,$04,$08,$00      ; $3e >
        db $70,$88,$08,$10,$20,$00,$20,$00      ; $3f ?
        db $70,$88,$98,$a8,$98,$80,$70,$00      ; $40 @
        db $20,$50,$88,$88,$f8,$88,$88,$00      ; $41 A
        db $f0,$88,$88,$f0,$88,$88,$f0,$00      ; $42 B
        db $70,$88,$80,$80,$80,$88,$70,$00      ; $43 C
        db $f0,$88,$88,$88,$88,$88,$f0,$00      ; $44 D
        db $f8,$80,$80,$f0,$80,$80,$f8,$00      ; $45 E
        db $f8,$80,$80,$f0,$80,$80,$80,$00      ; $46 F
        db $70,$88,$80,$b8,$88,$88,$70,$00      ; $47 G
        db $88,$88,$88,$f8,$88,$88,$88,$00      ; $48 H
        db $70,$20,$20,$20,$20,$20,$70,$00      ; $49 I
        db $08,$08,$08,$08,$88,$88,$70,$00      ; $4A J
        db $88,$90,$a0,$c0,$a0,$90,$88,$00      ; $4B K
        db $80,$80,$80,$80,$80,$80,$f8,$00      ; $4C L
        db $88,$d8,$a8,$a8,$88,$88,$88,$00      ; $4D M
        db $88,$c8,$c8,$a8,$98,$98,$88,$00      ; $4E N
        db $70,$88,$88,$88,$88,$88,$70,$00      ; $4F O
        db $f0,$88,$88,$f0,$80,$80,$80,$00      ; $50 P
        db $70,$88,$88,$88,$88,$a8,$90,$68      ; $51 Q
        db $f0,$88,$88,$f0,$a0,$90,$88,$00      ; $52 R
        db $70,$88,$80,$70,$08,$88,$70,$00      ; $53 S
        db $f8,$20,$20,$20,$20,$20,$20,$00      ; $54 T
        db $88,$88,$88,$88,$88,$88,$70,$00      ; $55 U
        db $88,$88,$88,$88,$50,$50,$20,$00      ; $56 V
        db $88,$88,$88,$a8,$a8,$d8,$88,$00      ; $57 W
        db $88,$88,$50,$20,$50,$88,$88,$00      ; $58 X
        db $88,$88,$88,$70,$20,$20,$20,$00      ; $59 Y
        db $f8,$08,$10,$20,$40,$80,$f8,$00      ; $5A Z
        db $78,$60,$60,$60,$60,$60,$78,$00      ; $5B [
        db $00,$80,$40,$20,$10,$08,$00,$00      ; $5C \
        db $F0,$30,$30,$30,$30,$30,$F0,$00      ; $5D ]
        db $20,$50,$88,$00,$00,$00,$00,$00      ; $5E 
        db $00,$00,$00,$00,$00,$00,$f8,$00      ; $5F _
        db $40,$20,$10,$00,$00,$00,$00,$00      ; $60 
        db $00,$00,$68,$98,$88,$98,$68,$00      ; $61 a
        db $80,$80,$f0,$88,$88,$88,$f0,$00      ; $62 b
        db $00,$00,$78,$80,$80,$80,$78,$00      ; $63 c
        db $08,$08,$68,$98,$88,$98,$68,$00      ; $64 d
        db $00,$00,$70,$88,$f8,$80,$70,$00      ; $65 e
        db $30,$48,$40,$e0,$40,$40,$40,$00      ; $66 f
        db $00,$00,$78,$88,$88,$78,$08,$70      ; $67 g
        db $80,$80,$f0,$88,$88,$88,$88,$00      ; $68 h
        db $20,$00,$60,$20,$20,$20,$70,$00      ; $69 i
        db $08,$00,$18,$08,$88,$88,$70,$00      ; $6a j
        db $80,$80,$88,$90,$e0,$90,$88,$00      ; $6b k
        db $60,$20,$20,$20,$20,$20,$70,$00      ; $6c l
        db $00,$00,$d0,$a8,$a8,$a8,$a8,$00      ; $6d m
        db $00,$00,$b0,$c8,$88,$88,$88,$00      ; $6e n
        db $00,$00,$70,$88,$88,$88,$70,$00      ; $6f o
        db $00,$00,$f0,$88,$88,$88,$f0,$80      ; $70 p
        db $00,$00,$78,$88,$88,$88,$78,$08      ; $71 q
        db $00,$00,$b8,$c0,$80,$80,$80,$00      ; $72 r
        db $00,$00,$78,$80,$70,$08,$f0,$00      ; $73 s
        db $20,$20,$f8,$20,$20,$20,$20,$00      ; $74 t
        db $00,$00,$88,$88,$88,$98,$68,$00      ; $75 u
        db $00,$00,$88,$88,$88,$50,$20,$00      ; $76 v
        db $00,$00,$88,$a8,$a8,$a8,$50,$00      ; $77 w
        db $00,$00,$88,$50,$20,$50,$88,$00      ; $78 x
        db $00,$00,$88,$88,$98,$68,$08,$70      ; $79 y
        db $00,$00,$f8,$10,$20,$40,$f8,$00      ; $7a z
        db $18,$20,$20,$40,$20,$20,$18,$00      ; $7b {
        db $20,$20,$20,$20,$20,$20,$20,$00      ; $7c |
        db $c0,$20,$20,$10,$20,$20,$c0,$00      ; $7d } 
        db $00,$00,$40,$a8,$10,$00,$00,$00      ; $7e
        db $70,$70,$20,$f8,$20,$70,$50,$00      ; $7f
    endif

    if MSX+SMS
      if FM_SUPPORT
	;
	; Program FM instrument
	;
program_fm:
	ld de,fm_data
	ld bc,8
	ldir
	ld a,1
	ld (fm_new),a
	; Cannot load instrument here, as it could imply bank switching.
	ret
      endif
    endif

    if MSX
palette_default:
	ld hl,msx2_default_palette
palette_load:
	ld a,($002d)
	or a
	ret z
	ld bc,$0010
	di
	call WRTVDP
	ld bc,32*256+VDP+2
	otir
	ei
	ret

msx2_default_palette:
	dw $000,$000,$611,$733,$117,$327,$151,$627
	dw $171,$373,$661,$664,$411,$265,$555,$777
    endif

    if MSX&2
define_sprite_color:
	ex de,hl
	add a,a		; x2
	add a,a		; x4
	add a,a		; x8
	add a,a		; x16
	ld c,a
	ld b,0
	rl b
	pop af
	pop hl
	push af
	add hl,hl	; x2
	add hl,hl	; x4
	add hl,hl	; x8
	ld h,$f8/2
	add hl,hl	; x16
	ex de,hl
	di
	call LDIRVM
	ei
	ret

update_sprite2:
	pop bc
	ld (sprite_data+2),a
	pop af
	ld (sprite_data+1),a
	pop af
	ld (sprite_data),a
	pop af
	; A = Sprite number
	push bc
	ld d,sprites>>8
	add a,a
	add a,a
	ld e,a
	ld hl,sprite_data
	ldi
	ldi
	ldi
	ret

	;
	; Register that must be set for V9938 (MSX2) because larger VRAM:
	; Reg. 2 =  0  A16 A15 A14 A13 A12 A11 A10  Pattern name table.
	; Reg. 3 = A13  1   1   1   1   1   1   1   Color table (reg. D)
	; Reg. 10=  0   0   0   0   0  A16 A15 A14  Color table high bits.
	; Reg. 4 =  0   0  A16 A15 A14 A13  1   1   Bitmap table (reg. E)
	; Reg. 5 = A14 A13 A12 A11 A10  A9  1   1   Sprite attribute table...
	; Reg. 11=  0   0   0   0   0   0  A16 A15  ...and high bits.
	; Reg. 6 =  0   0  A16 A15 A14 A13 A12 A11  Sprite pattern generator
	;
mode_4:
	ld hl,mode
	res 3,(hl)
	set 4,(hl)
    if MSX&2
	res 5,(hl)
    endif
	ld bc,$0400	; Normal mode but with enhanced sprites enabled.
	ld de,$ff03	; $2000 for color table, $0000 for bitmaps.
	call vdp_generic_mode
	ld bc,$000a	; Reg. 10 (high bits of color table)
	call WRTVDP
			; The value $f4 seems logical but it makes colors
			; for sprites 0-7 replicate in sprites 8-15,
			; 16-23, and 24-31. Not described in Yamaha docs,
			; but emulated by OpenMSX and BlueMSX.
	ld bc,$f705	; $fa00 for sprite attribute table...
	call WRTVDP	; ...so sprite colors appear at $f800-$f9ff.
	ld bc,$010b	; Reg. 11 (high bits of sprite attribute table)
	call WRTVDP
	ld hl,($0004)   
	inc h
	ld de,$0100
	ld bc,$0300
	call LDIRVM3
	call nmi_on
	ld hl,$2000
	ld bc,$1800
	ld a,$f0
	call FILVRM2
	call cls
	jp vdp_generic_sprites
    endif

    if SMS
palette_default:
	ld hl,sms_default_palette
palette_load:
	push hl
	di
	ld hl,$c000
	call SETWRT
	pop hl
      if GAMEGEAR
	ld bc,64*256+VDP
      else
	ld bc,32*256+VDP
      endif
	outi
	jp nz,$-2
	ei
	ret

	; TMS9118-alike palette
sms_default_palette:
      if GAMEGEAR
	dw $000,$000,$4c2,$7d5,$e55,$f77,$45d,$fe4
	dw $55f,$77f,$5cd,$8ce,$3b2,$b5c,$ccc,$fff
	dw $000,$000,$4c2,$7d5,$e55,$f77,$45d,$fe4
	dw $55f,$77f,$5cd,$8ce,$3b2,$b5c,$ccc,$fff
      else
	db $00,$00,$0c,$2e,$20,$30,$02,$3c,$17,$2B,$0f,$2f,$08,$33,$2a,$3f
	db $00,$00,$0c,$2e,$20,$30,$02,$3c,$17,$2B,$0f,$2f,$08,$33,$2a,$3f
      endif

mode_4:
	di
	ld bc,$0400
	call WRTVDP
	ld bc,$a201
	call WRTVDP
	ld bc,$0f02	; $3800 for pattern table (required bit 0 set to 1 for SMS1)
	call WRTVDP
	ld bc,$ff03	; Not used (required value for SMS1)
	call WRTVDP
	ld bc,$0704	; Not used (required value for SMS1)
	call WRTVDP
	ld bc,$7f05	; $3f00 for sprite attribute table (required bit 0 set to 1)
	call WRTVDP
	ld bc,$0706	; $2000 for sprites bitmaps (or $03 for $0000)
	call WRTVDP
	ld bc,$0007	
	call WRTVDP
	ld bc,$0008	; Background X scroll	
	call WRTVDP
	ld bc,$0009	; Background Y scroll	
	call WRTVDP
	ld hl,$20*32	; Point to space character bitmap
	call SETWRT
	ld hl,font_bitmaps
	ld c,96
.1:	ld b,8
.2:	ld a,(hl)
	out (VDP),a
	ld a,(hl)
	out (VDP),a
	ld a,(hl)
	out (VDP),a
	ld a,(hl)
	out (VDP),a
	inc hl
	djnz .2
	dec c
	jp nz,.1
	ei
	call cls
	di
	ld hl,$3f00
	ld bc,$0040
	ld a,$e0
	call FILVRM
	ld hl,sprites
	ld de,sprites+1
	ld bc,63
	ld (hl),$e0
	ldir
	ei
	call palette_default
	jp ENASCR

    else
vdp_generic_mode:
	call nmi_off
	call WRTVDP
	ld bc,$a201
	call WRTVDP
	ld bc,$0602	; $1800 for pattern table.
	call WRTVDP
	ld b,d
	ld c,$03	; for color table.
	call WRTVDP
	ld b,e
	ld c,$04	; for bitmap table
	call WRTVDP
	ld bc,$3605	; $1b00 for sprite attribute table.
	call WRTVDP
	ld bc,$0706	; $3800 for sprites bitmaps.
	call WRTVDP
	ld bc,$0107
	jp WRTVDP

mode_0:
	ld hl,mode
	res 3,(hl)
	res 4,(hl)
    if MSX&2
	res 5,(hl)
    endif
	ld bc,$0200
	ld de,$ff03	; $2000 for color table, $0000 for bitmaps.
	call vdp_generic_mode
    if COLECO
      if PENCIL
        ld hl,($0013)
      else
	ld hl,($006c)
      endif
	ld de,-128
	add hl,de
    endif
    if SG1000+SVI+SORD+MEMOTECH+EINSTEIN+PV2000+NABU
	ld hl,font_bitmaps
    endif
    if MSX
	ld hl,($0004)   
	inc h
    endif
	ld de,$0100
	ld bc,$0300
	call LDIRVM3
	call nmi_on
	ld hl,$2000
	ld bc,$1800
	ld a,$f0
	call FILVRM2
	call cls
vdp_generic_sprites:
	call nmi_off
	ld a,(mode)
	bit 4,a
	ld hl,$1b00
	ld a,$d1
	jr z,$+6
	ld h,$fa
	ld a,$e0
	ld bc,$0080
	call FILVRM
	ld hl,sprites
	ld de,sprites+1
	ld bc,127
	ld (hl),a
	ldir
	call nmi_on
	jp ENASCR

    if MODULE_MODE_1
mode_1:
	ld hl,mode
	res 3,(hl)
	res 4,(hl)
    if MSX&2
	res 5,(hl)
    endif
	ld bc,$0200
	ld de,$ff03	; $2000 for color table, $0000 for bitmaps.
	call vdp_generic_mode
	call nmi_on
	ld hl,$0000
	ld bc,$1800
	xor a
	call FILVRM2
	ld hl,$2000
	ld bc,$1800
	ld a,$f0
	call FILVRM2
	ld hl,$1800
.1:	call nmi_off
	ld b,32
.2:	ld a,l
	call WRTVRM
	inc hl
	djnz .2
	call nmi_on
	ld a,h
	cp $1b
	jp nz,.1
	jp vdp_generic_sprites
    endif

    if MODULE_MODE_2
mode_2:
	ld hl,mode
	set 3,(hl)
	res 4,(hl)
    if MSX&2
	res 5,(hl)
    endif
	ld bc,$0000
	ld de,$8000	; $2000 for color table, $0000 for bitmaps.
	call vdp_generic_mode
    if COLECO
      if PENCIL
        ld hl,($0013)
      else
	ld hl,($006c)
      endif
	ld de,-128
	add hl,de
    endif
    if SG1000+SMS+SVI+SORD+MEMOTECH+EINSTEIN+PV2000+NABU
	ld hl,font_bitmaps
    endif
    if MSX
	ld hl,($0004)   
	inc h
    endif
	ld de,$0100
	ld bc,$0300
	call LDIRVM
	call nmi_on
	ld hl,$2000
	ld bc,$0020
	ld a,$f0
	call FILVRM
	call cls
	jp vdp_generic_sprites
    endif

    endif

    if MSX
ENASLT: EQU $0024       ; Select slot (H=Addr, A=Slot)
RSLREG: EQU $0138       ; Read slot status in A

        ;
        ; Get slot mapping
        ; B = 16K bank (0 for $0000, 1 for $4000, 2 for $8000, 3 for $c000)
        ; A = Current slot selection status (CALL RSLREG)
        ;
get_slot_mapping:
        call rotate_slot
        ld c,a
        add a,$C1       ; EXPTBL
        ld l,a
        ld h,$FC
        ld a,(hl)
        and $80         ; Get expanded flag
        or c
        ld c,a
        inc hl
        inc hl
        inc hl
        inc hl
        ld a,(hl)       ; SLTTBL
        call rotate_slot
        rlca
        rlca
        or c            ; A contains bit 7 = Marks expanded
                        ;            bit 6 - 4 = Doesn't care
                        ;            bit 3 - 2 = Secondary mapper
                        ;            bit 1 - 0 = Primary mapper
        ret

rotate_slot:
        push bc
        dec b
        inc b
        jr z,.1
.0:     rrca
        rrca
        djnz .0
.1:     and 3
        pop bc
        ret

    endif

nmi_handler:
	push af
	push hl
	ld hl,mode
	bit 0,(hl)
	jr z,.1
	set 1,(hl)
	pop hl
	pop af
	retn

.0:	res 1,(hl)

.1:	push bc
	push de
  if CVBASIC_BANK_SWITCHING
    if COLECO
	ld a,($ffbf)
    endif
    if SG1000+SMS
	ld a,($7fbf)
    endif
    if MSX
	ld a,($bfff)
    endif
	push af
  endif
    if SORD+MEMOTECH
        call ctc_reti
    endif
    if SG1000+MSX+SVI+SORD+MEMOTECH+NABU
	in a,(VDPR+1)
	ld (vdp_status),a
    endif
    if SMS
	in a,(VDPR+1)
	or a
	jp m,.8
	jp exit_int
.8:
	ld (vdp_status),a
    endif

	;
	; Update of sprite attribute table
	;
    if SMS
	bit 2,(hl)
	jr z,.4
	ld hl,$3f00
	call SETWRT
	ld hl,sprites
	ld bc,$4000+VDP
	otir	; In VBLANK
	ld hl,$3f80
	call SETWRT
	ld hl,sprites+128
	ld bc,$8000+VDP
	otir	; In VBLANK
	jr .5

.4:	ld hl,$3f00
	call SETWRT
	ld a,(flicker)
	inc a
	and $3f
	ld (flicker),a
	ld l,a
	ld h,sprites>>8
	ld bc,$4000+VDP
	ld de,6
	outi
	add hl,de
	res 6,l
	outi
	add hl,de
	res 6,l
	outi
	add hl,de
	res 6,l
	outi
	add hl,de
	res 6,l
	jp nz,$-20
	ld hl,$3f80
	call SETWRT
	ld a,(flicker)
	add a,a
	or $80
	ld l,a
	ld bc,$8000+VDP
	ld de,12
.6:
	ld h,sprites>>8
	outi
	nop
	nop
	nop
	outi		; 16
	add hl,de	; 11
	set 7,l		; 8
	ld h,sprites>>8
	outi
	nop
	nop
	nop
	outi		; 16
	add hl,de	; 11
	set 7,l		; 8
	jp nz,.6	; 10
.5:
    else
	ld bc,$8000+VDP
	bit 2,(hl)
	jr z,.4
	bit 4,(hl)
	ld hl,$1b00
	jr z,$+4
.10:
	ld h,$fa
	call SETWRT
	ld hl,sprites
.7:
  if MSX&2
	outi
	outi
	outi
	outi
	jp nz,.7
  else
    if PV2000
	ld a,(hl)
	ld (VDP),a
	inc hl
	djnz .7
    else
    if MEMOTECH+EINSTEIN+SG1000
	nop
	nop
    endif
	outi
	jp nz,.7
    endif
  endif
	jr .5

.4:
	bit 4,(hl)
	ld hl,$1b00
	jr nz,.10	; No flicker sprites in MSX2 (MODE 4)
	call SETWRT
	ld a,(flicker)
	add a,$04
	ld (flicker),a
	ld de,24
	ld b,128
	ld l,a
    if SORD
    else
	ld h,sprites>>8
    endif
.6:
    if SORD
	set 7,l
	ld h,sprites>>8
    else
	res 7,l
    endif
    if PV2000
	ld a,(hl)	;  7  8
	ld (VDP),a	; 13 14
	inc hl		;  6  7
	dec b		;  4  5
	ld a,(hl)
	ld (VDP),a
	inc hl
	dec b
	ld a,(hl)
	ld (VDP),a
	inc hl
	dec b
	ld a,(hl)
	ld (VDP),a
	inc hl
	dec b
    else
	outi
	jp $+3
    if MEMOTECH+EINSTEIN+SG1000
	nop
	nop
    endif
	outi
	jp $+3
    if MEMOTECH+EINSTEIN+SG1000
	nop
	nop
    endif
	outi
	jp $+3
    if MEMOTECH+EINSTEIN+SG1000
	nop
	nop
    endif
	outi
	jp $+3
    if MEMOTECH+EINSTEIN+SG1000
	nop
	nop
    endif
    endif
	add hl,de
	jp nz,.6
.5:
    endif

    if COLECO
      if COLECO_SPINNER
        DI
      endif
	out (JOYSEL),a
	ex (sp),hl
	ex (sp),hl
	in a,(JOY1)
	or $b0
	ld b,a
	in a,(JOY2)
      if COLECO_SPINNER
        EI
      endif
	or $b0
	ld c,a

      if COLECO_SPINNER
        DI
      endif
	out (KEYSEL),a
	ex (sp),hl
	ex (sp),hl
	in a,(JOY1)
	ld d,a
	in a,(JOY2)
      if COLECO_SPINNER
        EI
      endif
	ld e,a

	ld a,d
	rlca
	or $7f
	and b
	cpl
	ld (joy1_data),a

	ld a,e
	rlca
	or $7f
	and c
	cpl
	ld (joy2_data),a

      if MODULE_KEYPAD
	ld a,d
	and $0f
	ld l,a
	ld h,0
	ld bc,keypad_table
	add hl,bc
	ld a,(hl)
	ld (key1_data),a

	ld a,e
	and $0f
	ld l,a
	ld h,0
	add hl,bc
	ld a,(hl)
	ld (key2_data),a
      endif
    endif
    if SG1000+SMS
	ld a,$07
	out ($de),a
	ld b,$ff
	in a,(JOY1)	; Port $dc
	ld h,a
	in a,(JOY2)	; Port $de
	ld l,a
	in a,($de)
	cp 7		; SC3000 keyboard?
	jp nz,.sg1000	; No, jump.

	ld a,$00	; Row 0
	out ($de),a
	in a,($dc)
	rra
	ld c,1
	jr nc,.sg1
	in a,($dd)
	rra
	ld c,8
	jr nc,.sg1
	ld a,$01	; Row 1
	out ($de),a
	in a,($dc)
	rra
	ld c,2
	jr nc,.sg1
	in a,($dd)
	rra
	ld c,9
	jr nc,.sg1
	ld a,$02	; Row 2
	out ($de),a
	in a,($dc)
	rra
	ld c,3
	jr nc,.sg1
	in a,($dd)
	rra
	ld c,0
	jr nc,.sg1
	ld a,$03	; Row 3
	out ($de),a
	in a,($dc)
	bit 4,a
	ld c,10
	jr z,.sg1
	rra
	ld c,4
	jr nc,.sg1
	ld a,$04	; Row 4
	out ($de),a
	in a,($dc)
	rra
	ld c,5
	jr nc,.sg1
	ld a,$05	; Row 5
	out ($de),a
	in a,($dc)
	bit 6,a
	ld c,11
	jr z,.sg1
	rra
	ld c,6
	jr nc,.sg1
	ld a,$06	; Row 6
	out ($de),a
	in a,($dc)
	rra
	ld c,7
	jr nc,.sg1
	ld c,15
.sg1:	ld a,c
	ld (key1_data),a

	ld a,$04
	out ($de),a
	in a,($dc)
	bit 5,a		; Keyboard down.
	jr nz,$+4
	res 1,h
	ld a,$05
	out ($de),a
	in a,($dc)
	bit 5,a		; Keyboard left.
	jr nz,$+4
	res 2,h
	ld a,$06
	out ($de),a
	in a,($dc)
	bit 5,a		; Keyboard right.
	jr nz,$+4
	res 3,h
	bit 6,a		; Keyboard up.
	jr nz,$+4
	res 0,h
	ld a,$02
	out ($de),a
	in a,($dc)
	bit 4,a		; Keyboard Ins
	jr nz,$+4
	res 4,h
	ld a,$03
	out ($de),a
	in a,($dc)
	bit 4,a		; Keyboard Del
	jr nz,$+4
	res 5,h
.sg1000:
        bit 0,h		; Port A - Up
        jr nz,$+4
        res 0,b
        bit 1,h		; Port A - Down
        jr nz,$+4
        res 2,b
        bit 2,h		; Port A - Left
        jr nz,$+4
        res 3,b
        bit 3,h		; Port A - Right
        jr nz,$+4
        res 1,b
        bit 4,h		; Port A - TL
        jr nz,$+4
        res 6,b
        bit 5,h		; Port A - TR
        jr nz,$+4
        res 7,b
	ld a,b
	cpl
	ld (joy1_data),a

	ld a,$ff
        bit 6,h		; Port B - Up
        jr nz,$+4
        res 0,a
        bit 7,h		; Port B - Down
        jr nz,$+4
        res 2,a

        bit 0,l		; Port B - Left
        jr nz,$+4
        res 3,a
        bit 1,l		; Port B - Right
        jr nz,$+4
        res 1,a
        bit 2,l		; Port B - TL
        jr nz,$+4
        res 6,a
        bit 3,l		; Port B - TR
        jr nz,$+4
        res 7,a
	cpl
	ld (joy2_data),a

    endif
    if MSX
	; Keyboard matrix from https://map.grauw.nl/articles/keymatrix.php
	ld a,15
	call RDPSG
	and $80		
	or $5c		; Read joystick 2.
	ld e,a
	ld a,15
	call WRTPSG
	ld a,14
	call RDPSG
	ld b,$ff
	bit 0,a
	jr nz,$+4
	res 0,b
	bit 3,a
	jr nz,$+4
	res 1,b
	bit 1,a
	jr nz,$+4
	res 2,b
	bit 2,a
	jr nz,$+4
	res 3,b
	bit 4,a
	jr nz,$+4
	res 6,b
	bit 5,a
	jr nz,$+4
	res 7,b
	ld a,b
	cpl
	ld (joy2_data),a

	in a,($aa)
	and $f0
	or $00
	out ($aa),a
	in a,($a9)
	cp $ff
	ld c,$ff
	jr nz,.key1
	in a,($aa)
	and $f0
	or $01
	out ($aa),a
	in a,($a9)
	and $03
	cp $03
	ld c,$07
	jr nz,.key1
	in a,($aa)
	and $f0
	or $07
	out ($aa),a
	in a,($a9)
	bit 5,a		; BS
	ld c,$0a
	jr z,.key2
	bit 7,a		; RET
	ld c,$0b
	jr z,.key2
	ld c,$0f
	jr .key2

.key1:	rra
	inc c
	jr c,.key1
.key2:
	ld a,c
	ld (key1_data),a	

        ld b,$ff
	in a,($aa)
	and $f0
	or $08
	out ($aa),a
	in a,($a9)
	bit 5,a
	jr nz,$+4
        res 0,b
	bit 7,a
	jr nz,$+4
        res 1,b
        bit 6,a
        jr nz,$+4
        res 2,b
        bit 4,a
        jr nz,$+4
        res 3,b
	bit 0,a
	jr nz,$+4
	res 6,b
	in a,($aa)
	and $f0
	or $04
	out ($aa),a
	in a,($a9)
	bit 2,a
	jr nz,$+4
	res 7,b

	ld a,15
	call RDPSG
	and $80
	or $23		; Read joystick 1.
	ld e,a
	ld a,15
	call WRTPSG
	ld a,14
	call RDPSG
	bit 0,a
	jr nz,$+4
	res 0,b
	bit 3,a
	jr nz,$+4
	res 1,b
	bit 1,a
	jr nz,$+4
	res 2,b
	bit 2,a
	jr nz,$+4
	res 3,b
	bit 4,a
	jr nz,$+4
	res 6,b
	bit 5,a
	jr nz,$+4
	res 7,b

	ld a,b
	cpl
	ld (joy1_data),a
    endif
    if SVI
	ld a,14
	call RDPSG
	ld b,$ff
	bit 4,a
	jr nz,$+4
	res 0,b
	bit 7,a
	jr nz,$+4
	res 1,b
	bit 5,a
	jr nz,$+4
	res 2,b
	bit 6,a
	jr nz,$+4
	res 3,b

	in a,($98)
	bit 5,a
	jr nz,$+4
	res 6,b
	ld a,b
	cpl
	ld (joy2_data),a

	ld a,$10
	out ($96),a
	in a,($99)
	cp $ff
	ld c,$ff
	jr nz,.key1
	ld a,$11
	out ($96),a
	in a,($99)
	and $03
	cp $03
	ld c,$07
	jr nz,.key1
	ld a,$16
	out ($96),a
	in a,($99)
	bit 6,a
	ld c,$0b
	jr z,.key2
	ld a,$15
	out ($96),a
	in a,($99)
	bit 6,a
	ld c,$0a
	jr z,.key2
	ld c,$0f
	jr .key2

.key1:	rra
	inc c
	jr c,.key1
.key2:
	ld a,c
	ld (key1_data),a	

        ld b,$ff
	ld a,$15
	out ($96),a
	in a,($99)
	bit 7,a
	jr nz,$+4
        res 0,b
	ld a,$18
	out ($96),a
	in a,($99)
	bit 7,a
	jr nz,$+4
        res 1,b
	ld a,$17
	out ($96),a
	in a,($99)
	bit 7,a
        jr nz,$+4
        res 2,b
	ld a,$16
	out ($96),a
	in a,($99)
	bit 7,a
        jr nz,$+4
        res 3,b
	ld a,$18
	out ($96),a
	in a,($99)
	bit 0,a
	jr nz,$+4
	res 6,b
	ld a,$13
	out ($96),a
	in a,($99)
	bit 5,a
	jr nz,$+4
	res 7,b

	ld a,14
	call RDPSG
	bit 0,a
	jr nz,$+4
	res 0,b
	bit 3,a
	jr nz,$+4
	res 1,b
	bit 1,a
	jr nz,$+4
	res 2,b
	bit 2,a
	jr nz,$+4
	res 3,b
	
	in a,($98)
	bit 4,a
	jr nz,$+4
	res 6,b
	ld a,b
	cpl
	ld (joy1_data),a
    endif
    if SORD
	ld bc,$ffff
	in a,($37)	; Read joystick
	rra
	jr nc,$+4
	res 1,b
	rra
	jr nc,$+4
	res 0,b
	rra
	jr nc,$+4
	res 3,b
	rra
	jr nc,$+4
	res 2,b
	rra
	jr nc,$+4
	res 1,c
	rra
	jr nc,$+4
	res 0,c
	rra
	jr nc,$+4
	res 3,c
	rra
	jr nc,$+4
	res 2,c
	in a,($31)
	rra
	jr nc,$+4
	res 6,b
	rra
	jr nc,$+4
	res 7,b
	rra
	rra
	rra
	jr nc,$+4
	res 6,c
	rra
	jr nc,$+4
	res 7,c
	ld a,b
	cpl
	ld (joy1_data),a
	ld a,c
	cpl
	ld (joy2_data),a
	in a,($31)	; Keyboard 1-8
	or a
	ld c,$00
	jr nz,.key3
	in a,($35)	
	bit 0,a		; 9
	ld c,$09
	jr nz,.key5
	bit 1,a		; 0
	ld c,$00
	jr nz,.key5
	bit 7,a		; Backspace
	ld c,$0a
	jr nz,.key5
	in a,($30)
	bit 7,a		; Enter
	ld c,$0b	
	jr nz,.key5
	ld c,$0f
	jr .key5

.key3:	rra
	inc c
	jr nc,.key3
.key5:
	ld a,c
	ld (key1_data),a	

    endif
    if MEMOTECH
	ld bc,$ffff

        ld a,$fb
        out ($05),a	; Select keyboard row.
        ex (sp),hl
        ex (sp),hl
        in a,($05)	; Read keyboard data.
        bit 7,a
        jr nz,$+4
        res 0,b         ; Up direction.
        bit 3,a		; Y
        jr nz,$+4
        res 0,c		; Up direction.

        ld a,$ef
        out ($05),a	; Select keyboard row.
        ex (sp),hl
        ex (sp),hl
        in a,($05)	; Read keyboard data.
        bit 7,a
        jr nz,$+4
        res 1,b         ; Right key.
        ld a,$bf
        out ($05),a	; Select keyboard row.
        ex (sp),hl
        ex (sp),hl
        in a,($05)	; Read keyboard data.
        bit 7,a
        jr nz,$+4
        res 2,b         ; Down key.
        ld a,$f7
        out ($05),a	; Select keyboard row.
        ex (sp),hl
        ex (sp),hl
        in a,($05)	; Read keyboard data.
        bit 7,a
        jr nz,$+4
        res 3,b         ; Left key.
        ld a,$df
        out ($05),a	; Select keyboard row.
        ex (sp),hl
        ex (sp),hl
        in a,($05)	; Read keyboard data.
        bit 7,a         ; Home key.
        jr nz,$+4
        res 6,b         ; Button 1

        ld a,$7F
        out ($05),a	; Select keyboard row.
        ex (sp),hl
        ex (sp),hl
        in a,($05)	; Read keyboard data.
        bit 2,a		; B
        jr nz,$+4
        res 0,c         ; Up key.
        bit 1,a		; C
        jr nz,$+4
        res 1,c         ; Right key.
        bit 3,a		; M
        jr nz,$+4
        res 2,c         ; Down key.
        bit 0,a		; Z
        jr nz,$+4
        res 3,c         ; Left key.
	bit 5,a		; -
	jr nz,$+4
	res 7,c		; Button 2 for player 2.
	bit 7,a		; -
	jr nz,$+4
	res 7,b		; Button 2 for player 1.
        in a,($06)	; Read keyboard data.
        bit 0,a         ; Space
        jr nz,$+4
        res 6,c         ; Button 1.
	ld a,b
	cpl
	ld (joy1_data),a
	ld a,c
	cpl
	ld (joy2_data),a

	ld a,$fe
	out ($05),a
	ex (sp),hl
	ex (sp),hl
	in a,($05)
	rra
	ld b,1
	jr nc,.mt1
	rra
	ld b,3
	jr nc,.mt1
	rra
	ld b,5
	jr nc,.mt1
	rra
	ld b,7
	jr nc,.mt1
	rra
	ld b,9
	jr nc,.mt1
	ld a,$df
	out ($05),a
	ex (sp),hl
	ex (sp),hl
	in a,($05)
	bit 6,a
	ld b,11
	jr z,.mt1
	ld a,$fd
	out ($05),a
	ex (sp),hl
	ex (sp),hl
	in a,($05)
	rra
	rra
	ld b,2
	jr nc,.mt1
	rra
	ld b,4
	jr nc,.mt1
	rra
	ld b,6
	jr nc,.mt1
	rra
	ld b,8
	jr nc,.mt1
	rra
	ld b,0
	jr nc,.mt1
	in a,($06)
	rra
	ld b,10
	jr nc,.mt1
	ld b,15
.mt1:
	ld a,b
	ld (key1_data),a
    endif
    if EINSTEIN
	ld bc,$ffff
        ld a,$0e
        out ($02),a  
        ld a,$f7
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a  
        in a,($02)
        bit 6,a
        jr nz,$+4
        res 0,b		; Up
        ld a,$0e
        out ($02),a
        ld a,$fb
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a 
        in a,($02)
        bit 4,a
        jr nz,$+4
        res 1,b		; Right
        ld a,$0e
        out ($02),a
        ld a,$fd
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a
        in a,($02)
        bit 5,a
        jr nz,$+4
        res 2,b		; Down
        ld a,$0e
        out ($02),a 
        ld a,$fd
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a
        in a,($02)
        bit 3,a
        jr nz,$+4
        res 3,b		; Left
        ld a,$0e
        out ($02),a
        ld a,$fe
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a  
        in a,($02)
        bit 6,a
        jr nz,$+4
        res 6,b         ; Fire
        ld a,$0e
        out ($02),a
        ld a,$7f
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a  
        in a,($02)
        bit 0,a
        jr nz,$+4
        res 7,b         ; 2nd fire
	ld a,b
	cpl
	ld (joy1_data),a
	ld a,c
	cpl
	ld (joy2_data),a

        ld a,$0e
        out ($02),a
        ld a,$ef
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a  
        in a,($02)
	rra
	ld b,7
	jr nc,.te1
	rra
	ld b,6
	jr nc,.te1
	rra
	ld b,5
	jr nc,.te1
	rra
	ld b,4
	jr nc,.te1
	rra
	ld b,3
	jr nc,.te1
	rra
	ld b,2
	jr nc,.te1
	rra
	ld b,1
	jr nc,.te1
        ld a,$0e
        out ($02),a
        ld a,$f7
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a  
        in a,($02)
	bit 3,a
	ld b,8
	jr z,.te1
	bit 4,a
	ld b,10
	jr z,.te1
        ld a,$0e
        out ($02),a
        ld a,$fb
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a  
        in a,($02)
	bit 6,a
	ld b,9
	jr z,.te1
        ld a,$0e
        out ($02),a
        ld a,$fe
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a  
        in a,($02)
	bit 5,a
	ld b,11
	jr z,.te1
        ld a,$0e
        out ($02),a
        ld a,$fd
        out ($03),a
        ex (sp),hl
        ex (sp),hl
        ld a,$0f
        out ($02),a  
        in a,($02)
	bit 7,a
	ld b,0
	jr z,.te1
	ld b,15
.te1:
	ld a,b
	ld (key1_data),a
    endif
    if PV2000
	ld bc,$ffff
	ld a,7
	out ($20),a
	ex (sp),hl
	ex (sp),hl
	in a,($20)
	bit 1,a
	jr z,$+4
	res 0,b
	bit 0,a
	jr z,$+4
	res 3,b
	ld a,6
	out ($20),a
	ex (sp),hl
	ex (sp),hl
	in a,($20)
	bit 1,a
	jr z,$+4
	res 1,b
	bit 0,a
	jr z,$+4
	res 2,b
	ld a,8
	out ($20),a
	ex (sp),hl
	ex (sp),hl
	in a,($20)
	bit 0,a
	jr z,$+4
	res 6,b
	bit 1,a
	jr z,$+4
	res 7,b
	ld a,b
	cpl
	ld (joy1_data),a
	ld a,c
	cpl
	ld (joy2_data),a
	ld a,0
	out ($20),a
	ex (sp),hl
	ex (sp),hl
	in a,($20)
	and $0f
	ld b,$04
	jr nz,.pv1
	in a,($10)
	and $0f
	ld b,$08
	jr nz,.pv1
	ld a,8
	out ($20),a
	ex (sp),hl
	ex (sp),hl
	in a,($10)
	ld b,11
	bit 0,a
	jr nz,.pv2
	ld a,4
	out ($20),a
	ex (sp),hl
	ex (sp),hl
	in a,($20)
	ld b,10
	bit 3,a
	jr nz,.pv2
	in a,($10)
	ld b,9
	bit 0,a
	jr nz,.pv2
	ld b,0
	bit 3,a
	jr nz,.pv2
	ld b,15
	jr .pv2

.pv1:	rra
	jr c,.pv2
	dec b
	rra
	jr c,.pv2
	dec b
	rra
	jr c,.pv2
	dec b
.pv2:	ld a,b
	ld (key1_data),a
    endif
    if NABU
	ld a,(nabu_data0)
	and $cf
	ld (joy1_data),a
	ld a,(nabu_data1)
	and $cf
	ld (joy2_data),a
	ld a,(nabu_data2)
	ld (key1_data),a
	ld a,$0f
	ld (nabu_data2),a
    endif

    if CVBASIC_MUSIC_PLAYER
	ld a,(music_mode)
	or a
	call nz,music_hardware
    endif

	ld hl,(frame)
	inc hl
	ld (frame),hl

	ld hl,lfsr	; Make LFSR more random
	inc (hl)
	inc (hl)
	inc (hl)

    if CVBASIC_MUSIC_PLAYER
	;
	; Music is played with a 50hz clock.
	;
	ld a,(ntsc)
	or a
	jr z,.2
	ld a,(music_tick)
	inc a
	cp 6
	jr nz,$+3
	xor a
	ld (music_tick),a
	jr z,.3
.2:
	ld a,(music_mode)
	or a
	call nz,music_generate
.3:
    endif

exit_int:
  if CVBASIC_BANK_SWITCHING
	pop af
    if COLECO
	ld l,a
	ld h,$ff
	ld a,(hl)
    endif
    if SG1000+SMS
	ld ($fffe),a
    endif
    if MSX
      if KONAMI
	ld ($8000),a
	inc a
	ld ($a000),a
      else
	ld ($7000),a
      endif
    endif
  endif
	pop de
	pop bc
	pop hl
    if COLECO
	in a,(VDP+1)
	ld (vdp_status),a
	pop af
	retn
    endif
    if SG1000+SMS+SVI+NABU
	pop af
        ei
        reti
    endif
    if MSX
	pop af
        ret
    endif
    if SORD+MEMOTECH
	pop af
        ei
        ret

ctc_reti:
	reti
    endif
    if EINSTEIN
	pop af
	ret
    endif
    if PV2000
	ld a,(VDP+1)
	ld (vdp_status),a
	pop af
	retn
    endif

    if NABU
keyboard_handler:
	push af
	push bc
	push hl
	in a,($90)
	ld c,a
	cp $0d	; Enter
	ld a,11
	jr z,.8
	ld a,c
	cp $7f	; Del
	ld a,10
	jr z,.8
	ld a,c
	cp $30
	jr c,.7
	cp $3a
	jr nc,.7
	sub $30
.8:	ld (nabu_data2),a
	jr .1
.7:
	cp $a0		; Is it data for joystick?
	jr c,.2
	cp $c0
	jr c,.joystick	; Yes, jump.
.2:
	ld hl,nabu_data0
	cp $80
	jr nz,.3
	res 4,(hl)	; Now data for joystick 1.
	jr .1
.3:
	cp $81
	jr nz,.4
	set 4,(hl)	; Now data for joystick 2.
	jr .1
.4:
	cp $e0		; Keys with up/down event?
	jr c,.1		; No, jump.
	and $0f		; Arrow right
	ld b,2
	jr z,.5
	dec a		; Arrow left
	ld b,8
	jr z,.5
	dec a		; Arrow up
	ld b,1
	jr z,.5
	dec a		; Arrow down
	ld b,4
	jr z,.5
	dec a		; |||>
	ld b,$80
	jr z,.5
	dec a		; <|||
	ld b,$40
	jr nz,.1
.5:	bit 4,c
	jr nz,.6	; Jump if depress event.
	ld a,(hl)
	or b		; Key pressed.
	ld (hl),a
	jr .1

.6:
	ld a,b
	cpl
	and (hl)	; Key depressed.
	ld (hl),a
	jr .1

.joystick:
	ld hl,nabu_data0
	bit 4,(hl)
	jr z,$+5
	ld hl,nabu_data1
	ld b,$00
	bit 3,c
	jr z,$+4
	set 0,b
	bit 2,c
	jr z,$+4
	set 1,b
	bit 1,c
	jr z,$+4
	set 2,b
	bit 0,c
	jr z,$+4
	set 3,b
	bit 4,c
	jr z,$+4
	set 6,b
	ld (hl),b
.1:
	pop hl
	pop bc
	pop af
	ei
	reti
    endif
    if SORD+SMS+(COLECO&COLECO_SPINNER)
wait:
	ld a,(frame)
	ld d,a
.1:
	ld a,(frame)
	cp d
	jr z,.1
	ret
    endif
    if EINSTEIN
wait:
	in a,(VDP+1)
	nop
	in a,(VDP+1)
	bit 7,a
	jr z,$-4
	ld (vdp_status),a
	jp nmi_handler
    endif
	;
	; The music player code comes from my
	; game Princess Quest for Colecovision (2012)
	;

        ;
        ; Init music player.
        ;
music_init:
    if COLECO+SG1000+SMS+SORD+MEMOTECH+PV2000
        ld a,$9f
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        ld a,$bf
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        ld a,$df
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        ld a,$ff
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        ld a,$ec
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
      if FM_SUPPORT
	ld a,7
	ld ($fffe),a
	ld a,(fm_slot)
	inc a   
	call nz,init_fm
      endif
    endif
    if COLECO+SG1000+SMS+MSX+SVI+SORD+MEMOTECH+PV2000
MIX_BASE:	equ $b8
    endif
    if EINSTEIN+NABU
MIX_BASE:	equ $78
    endif
    if MSX+SVI+EINSTEIN+NABU
	ld a,$08
	ld e,$00
	call WRTPSG
	ld a,$09
	ld e,$00
	call WRTPSG
	ld a,$0a
	ld e,$00
	call WRTPSG
	ld a,$07
	ld e,MIX_BASE
	call WRTPSG
      if FM_SUPPORT
      if KONAMI
	ld a,14
	ld ($8000),a
	inc a
	ld ($a000),a
      else
	ld a,7
	ld ($7000),a
      endif
	ld a,(fm_slot)
	inc a       
	call nz,init_fm
      endif
    endif
    if SGM
	ld b,$08
	xor a
	call ay3_reg
	ld b,$09
	call ay3_reg
	ld b,$0a
	call ay3_reg
	ld b,$07
	ld a,$b8
	call ay3_reg
    endif
    if CVBASIC_MUSIC_PLAYER
    else
	ret
    endif

    if CVBASIC_MUSIC_PLAYER
        ld a,$ff
        ld (audio_vol4hw),a
        ld a,$ec
        ld (audio_control),a
        ld a,MIX_BASE
        ld (audio_mix),a
	ld hl,music_silence
        ;
	; Play a music.
	; HL = Pointer to music.
        ;
music_play:
        call nmi_off
        ld a,(hl)          
        ld (music_timing),a
        inc hl
        ld (music_start),hl
        ld (music_pointer),hl
        xor a
        ld (music_note_counter),a
	inc a
	ld (music_playing),a
  if CVBASIC_BANK_SWITCHING
    if COLECO
	ld a,($ffbf)
    endif
    if SG1000+SMS
        ld a,($7fbf)
    endif
    if MSX
        ld a,($bfff)
    endif
        ld (music_bank),a
  endif
        jp nmi_on

        ;
        ; Generates music.
        ;
music_generate:
        ld a,(audio_mix)
        and $c0                 
        or $38
        ld (audio_mix),a
        xor a                ; Turn off all the sound channels.
        ld l,a
        ld h,a
        ld (audio_vol1),hl   ; audio_vol1/audio_vol2
        ld (audio_vol3),a
	ld a,$ff
	ld (audio_vol4hw),a

    if FM_SUPPORT
	ld a,(fm_enabled)
	or a
	jp z,.fm1
	ld a,(fm_slot)
	inc a
	jp z,.fm1
     if MSX
      if KONAMI
	ld a,14
	ld ($8000),a
	inc a
	ld ($a000),a
      else
	ld a,7
	ld ($7000),a
      endif
     endif
     if SMS
	ld a,7
	ld ($fffe),a
     endif
        ld a,(music_note_counter)
        or a
        jp nz,music_generate_fm.6
        ld hl,(music_pointer)
.fm15:  push hl
  if CVBASIC_BANK_SWITCHING
	ld a,(music_bank)
    if SG1000+SMS
        ld ($fffe),a
    endif
    if MSX
      if KONAMI
	ld ($8000),a
	inc a
	ld ($a000),a
      else
	ld ($7000),a
      endif
    endif
  endif
        ld b,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld e,(hl)
        pop hl
        ld a,(music_timing)
        rlca
        jr nc,.fm16
        ld e,d
        ld d,0
        jr .fm17

.fm16:  rlca
        jr nc,.fm17
        ld e,0
.fm17:  ld a,b		; Read first byte.
        cp -2           ; End of music?
        jr nz,.fm19     ; No, jump.
        xor a		; Keep at same place.
        ld (music_playing),a
        ret

.fm19:  cp -3           ; Repeat music?
	push af
     if MSX
      if KONAMI
	ld a,14
	ld ($8000),a
	inc a
	ld ($a000),a
      else
	ld a,7
	ld ($7000),a
      endif
     endif
     if SMS
	ld a,7
	ld ($fffe),a
     endif
	pop af
        jp nz,music_generate_fm.0
        ld hl,(music_start)
        jr .fm15

.fm1:
    endif

        ld a,(music_note_counter)
        or a
        jp nz,.6
        ld hl,(music_pointer)
.15:    push hl
  if CVBASIC_BANK_SWITCHING
	ld a,(music_bank)
    if COLECO
	ld e,a
	ld d,$ff
	ld a,(de)
    endif
    if SG1000+SMS
        ld ($fffe),a
    endif
    if MSX
      if KONAMI
	ld ($8000),a
	inc a
	ld ($a000),a
      else
	ld ($7000),a
      endif
    endif
  endif
        ld b,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld e,(hl)
        pop hl
        ld a,(music_timing)
        rlca
        jr nc,.16
        ld e,d
        ld d,0
        jr .17

.16:    rlca
        jr nc,.17
        ld e,0
.17:    ld a,b		; Read first byte.
        cp -2           ; End of music?
        jr nz,.19       ; No, jump.
        xor a		; Keep at same place.
        ld (music_playing),a
        ret

.19:    cp -3           ; Repeat music?
        jp nz,.0
        ld hl,(music_start)
        jr .15

.0:     ld a,(music_timing)
        and $3f         ; Restart note time.
        ld (music_note_counter),a
        ld a,b
        cp $3f          ; Sustain?
        jr z,.1
        rlca
        rlca
        and 3
        ld (music_instrument_1),a    
        ld a,b
        and $3f
        ld (music_note_1),a    
        xor a         
        ld (music_counter_1),a    
.1:     ld a,c          
        cp $3f          
        jr z,.2
        rlca
        rlca
        and 3
        ld (music_instrument_2),a    
        ld a,c
        and $3f
        ld (music_note_2),a    
        xor a         
        ld (music_counter_2),a    
.2:     ld a,d          
        cp $3f          
        jr z,.3
        rlca
        rlca
        and 3
        ld (music_instrument_3),a    
        ld a,d
        and $3f
        ld (music_note_3),a    
        xor a         
        ld (music_counter_3),a    
.3:     ld a,e          
        ld (music_drum),a
        xor a
        ld (music_counter_4),a
        inc hl
        inc hl
        inc hl
        ld a,(music_timing)
        and $c0
        jr nz,.14
        inc hl
.14:    ld (music_pointer),hl

.6:     ld a,(music_note_1)    
        or a            
        jr z,.7         
        ld bc,(music_instrument_1)
        call music_note2freq
        ld (audio_freq1),hl 
        ld (audio_vol1),a

.7:     ld a,(music_note_2)    
        or a            
        jr z,.8         
        ld bc,(music_instrument_2)
        call music_note2freq
        ld (audio_freq2),hl 
        ld (audio_vol2),a

.8:     ld a,(music_note_3)    
        or a            
        jr z,.9         
        ld bc,(music_instrument_3)
        call music_note2freq
        ld (audio_freq3),hl 
        ld (audio_vol3),a

.9:     ld a,(music_drum)    
        or a            
        jr z,.4         
        dec a           ; 1 - Long drum.
        jr nz,.5
        ld a,(music_counter_4)
        cp 3
        jp nc,.4
.10:    ld a,5
        ld (audio_noise),a
        call enable_drum
        jr .4

.5:     dec a           ; 2 - Short durm.
        jr nz,.11
        ld a,(music_counter_4)
        or a
        jp nz,.4
        ld a,8
        ld (audio_noise),a
        call enable_drum
        jr .4

.11:    ;dec a           ; 3 - Roll.
        ;jp nz,.4
        ld a,(music_timing)
        and $3e
        rrca
        ld b,a
        ld a,(music_counter_4)
        cp 2
        jp c,.10
        cp b
        jp c,.4
        dec a
        dec a
        cp b
        jp c,.10
.4:
        ld a,(music_counter_1)
        inc a
        cp $18
        jp nz,$+5
        sub $08
        ld (music_counter_1),a

        ld a,(music_counter_2)
        inc a
        cp $18
        jp nz,$+5
        sub $08
        ld (music_counter_2),a

        ld a,(music_counter_3)
        inc a
        cp $18
        jp nz,$+5
        sub $08
        ld (music_counter_3),a

        ld hl,music_counter_4
        inc (hl)
        ld hl,music_note_counter
        dec (hl)
        ret

        ;
        ; Converts note to frequency.
 	; Input:
	;   A = Note (1-62).
	;   B = Instrument counter.
	;   C = Instrument.
        ; Output:
	;   HL = Frequency.
	;   A = Volume.
	;
music_note2freq:
        add a,a
        ld e,a
        ld d,0
        ld hl,music_notes_table
        add hl,de
        ld a,(hl)
        inc hl
        ld h,(hl)
        ld l,a
        ld a,c
        or a
        jp z,music_piano
        dec a
        jp z,music_clarinet
        dec a
        jp z,music_flute
        ;
        ; Bass instrument.
        ;
music_bass:
        add hl,hl

        ;
        ; Piano instrument.
        ;
music_piano:
        ld a,b
        add a,.1&255
        ld c,a
        adc a,.1>>8
        sub c
        ld b,a
        ld a,(bc)
        ret

.1:
        db 12,11,11,10,10,9,9,8
        db 8,7,7,6,6,5,5,4
        db 4,4,5,5,4,4,3,3

        ;
        ; Clarinet instrument.
        ;
music_clarinet:
        ld a,b
        add a,.1&255
        ld c,a
        adc a,.1>>8
        sub c
        ld b,a
        ld a,(bc)
        ld e,a
        rlca
        sbc a,a
        ld d,a
        add hl,de
        srl h           
        rr l
        jp nc,.2
        inc hl
.2:     ld a,c
        add a,24
        ld c,a
	jr nc,$+3
	inc b
        ld a,(bc)
        ret

.1:
        db 0,0,0,0
        db -2,-4,-2,0
        db 2,4,2,0
        db -2,-4,-2,0
        db 2,4,2,0
        db -2,-4,-2,0

        db 13,14,14,13,13,12,12,12
        db 11,11,11,11,12,12,12,12
        db 11,11,11,11,12,12,12,12

        ;
        ; Flute instrument.
        ;
music_flute:
        ld a,b
        add a,.1&255
        ld c,a
        adc a,.1>>8
        sub c
        ld b,a
        ld a,(bc)
        ld e,a
        rlca
        sbc a,a
        ld d,a
        add hl,de
        ld a,c
        add a,24
        ld c,a
	jr nc,$+3
	inc b
        ld a,(bc)
        ret

.1:
        db 0,0,0,0
        db 0,1,2,1
        db 0,1,2,1
        db 0,1,2,1
        db 0,1,2,1
        db 0,1,2,1
                 
        db 10,12,13,13,12,12,12,12
        db 11,11,11,11,10,10,10,10
        db 11,11,11,11,10,10,10,10

        ;
        ; Emit sound.
        ;
music_hardware:
    if COLECO+SG1000+SMS+SORD+MEMOTECH+PV2000
	ld a,(music_mode)
	cp 4		; PLAY SIMPLE?
	jr c,.7		; Yes, jump.
        ld a,(audio_vol2)
        or a
        jp nz,.7
        ld a,(audio_vol3)
        or a
        jp z,.7
        ld (audio_vol2),a
        xor a
        ld (audio_vol3),a
        ld hl,(audio_freq3)
        ld (audio_freq2),hl
.7:
        ld hl,(audio_freq1)
        ld a,h
        cp 4
        ld a,$9f
        jp nc,.1
        ld a,l
        and $0f
        or $80
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ld a,h
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        ld a,(audio_vol1)
        add a,ay2sn&255
        ld l,a
        adc a,ay2sn>>8
        sub l
        ld h,a
        ld a,(hl)
        or $90
.1:     out (PSG),a
      if MEMOTECH
	in a,($03)
      endif

        ld hl,(audio_freq2)
        ld a,h
        cp 4
        ld a,$bf
        jp nc,.2
        ld a,l
        and $0f
        or $a0
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ld a,h
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        ld a,(audio_vol2)
        add a,ay2sn&255
        ld l,a
        adc a,ay2sn>>8
        sub l
        ld h,a
        ld a,(hl)
        or $b0
.2:     out (PSG),a
      if MEMOTECH
	in a,($03)
      endif

	ld a,(music_mode)
	cp 4		; PLAY SIMPLE?
	jr c,.6		; Yes, jump.

        ld hl,(audio_freq3)
        ld a,h
        cp 4
        ld a,$df
        jp nc,.3
        ld a,l
        and $0f
        or $c0
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        add hl,hl
        add hl,hl
        add hl,hl
        add hl,hl
        ld a,h
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        ld a,(audio_vol3)
        add a,ay2sn&255
        ld l,a
        adc a,ay2sn>>8
        sub l
        ld h,a
        ld a,(hl)
        or $d0
.3:     out (PSG),a
      if MEMOTECH
	in a,($03)
      endif

.6:
	ld a,(music_mode)
	and 1		; NO DRUMS?
	ret z		; Yes, return.

        ld a,(audio_vol4hw)
        inc a           
        jr z,.4        
        ld a,(audio_noise)
        cp 16
        ld b,$ec        
        jp c,.5
        ld b,$ed        
;       ld b,$ee        
.5:     ld a,(audio_control)
        cp b
        jr z,.4
        ld a,b
        ld (audio_control),a
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
.4:     ld a,(audio_vol4hw)
        out (PSG),a
      if MEMOTECH
	in a,($03)
      endif
        ret
    endif
    if MSX+SVI+EINSTEIN+NABU
	ld a,(music_mode)
	cp 4		; PLAY SIMPLE?
	jr c,.8		; Yes, jump.	
	ld hl,audio_freq1
	ld bc,$0b00
	ld a,c
	ld e,(hl)
	call WRTPSG
	inc hl
	inc c
	djnz $-7
	ret
.8:
	ld hl,audio_freq1
	ld bc,$0400
	ld a,c
	ld e,(hl)
	call WRTPSG
	inc hl
	inc c
	djnz $-7
	inc hl
	inc hl
	inc c
	inc c
	ld a,(music_mode)
	and 1
	jr z,.9
	ld a,c
	ld e,(hl)
	call WRTPSG
	inc hl
	inc c
	ld a,c
	ld e,(hl)
	call WRTPSG
	inc hl
	inc c
	jr .10
.9:	inc hl
	inc c
	inc hl
	inc c
.10:	ld b,$02
	ld a,c
	ld e,(hl)
	call WRTPSG
	inc hl
	inc c
	djnz $-7
	ret
    endif

        ;
        ; Enable drum.
        ;
enable_drum:
    if COLECO+SG1000+SMS+SORD+MEMOTECH+PV2000
        ld a,$f5
        ld (audio_vol4hw),a
    else
        ld hl,audio_mix
        ld a,(audio_vol2)
        or a
        jr nz,.1
        ld a,10
        ld (audio_vol2),a
        set 1,(hl)
.1:     res 4,(hl)
    endif
        ret

        ;
	; Musical notes table.
	;
music_notes_table:
        ; Silence - 0
        dw 0
    if MEMOTECH+EINSTEIN
	; Values for 4.00 mhz.
	; 2nd octave - Index 1
	dw 1911,1804,1703,1607,1517,1432,1351,1276,1204,1136,1073,1012
	; 3rd octave - Index 13
	dw 956,902,851,804,758,716,676,638,602,568,536,506
	; 4th octave - Index 25
	dw 478,451,426,402,379,358,338,319,301,284,268,253
	; 5th octave - Index 37
	dw 239,225,213,201,190,179,169,159,150,142,134,127
	; 6th octave - Index 49
	dw 119,113,106,100,95,89,84,80,75,71,67,63
	; 7th octave - Index 61
	dw 60,56,53
    else
	; Values for 3.58 mhz.
	; 2nd octave - Index 1
	dw 1710,1614,1524,1438,1357,1281,1209,1141,1077,1017,960,906
	; 3rd octave - Index 13
	dw 855,807,762,719,679,641,605,571,539,508,480,453
	; 4th octave - Index 25
	dw 428,404,381,360,339,320,302,285,269,254,240,226
	; 5th octave - Index 37
	dw 214,202,190,180,170,160,151,143,135,127,120,113
	; 6th octave - Index 49
	dw 107,101,95,90,85,80,76,71,67,64,60,57
	; 7th octave - Index 61
	dw 53,50,48
    endif

    if COLECO+SG1000+SMS+SORD+MEMOTECH+PV2000
        ;
        ; Converts AY-3-8910 volume to SN76489
        ;
ay2sn:
        db $0f,$0f,$0f,$0e,$0e,$0e,$0d,$0b,$0a,$08,$07,$05,$04,$03,$01,$00
    endif

music_silence:
	db 8
	db 0,0,0,0
	db -2
    endif

    if CVBASIC_COMPRESSION
define_char_unpack:
	ex de,hl
	pop af
	pop hl
	push af
	add hl,hl	; x2
	add hl,hl	; x4
	add hl,hl	; x8
    if SMS
	add hl,hl       ; x16
	add hl,hl       ; x32
    endif
	ex de,hl
    if SMS
    else
	ld a,(mode)
	and 8
	jp z,unpack3
    endif
	jp unpack

    if SMS
    else
define_color_unpack:
	ex de,hl
	pop af
	pop hl
	push af
	add hl,hl	; x2
	add hl,hl	; x4
	add hl,hl	; x8
	ex de,hl
	set 5,d
unpack3:
	call .1
	call .1
.1:
	push de
	push hl
	call unpack
	pop hl
	pop de
	ld a,d
	add a,8	
	ld d,a
	ret
    endif
	
        ;
        ; Pletter-0.5c decompressor (XL2S Entertainment & Team Bomba)
        ;
unpack:
; Initialization
        ld a,(hl)
        inc hl
	exx
        ld de,0
        add a,a
        inc a
        rl e
        add a,a
        rl e
        add a,a
        rl e
        rl e
        ld hl,.modes
        add hl,de
        ld c,(hl)
        inc hl
        ld b,(hl)
        push bc
        pop ix
        ld e,1
	exx
        ld iy,.loop

; Main depack loop
.literal:
        ex af,af'
        call nmi_off
        ld a,(hl)
        ex de,hl
        call WRTVRM
        ex de,hl
        inc hl
        inc de
        call nmi_on
        ex af,af'
.loop:   add a,a
        call z,.getbit
        jr nc,.literal

; Compressed data
	exx
        ld h,d
        ld l,e
.getlen: add a,a
        call z,.getbitexx
        jr nc,.lenok
.lus:    add a,a
        call z,.getbitexx
        adc hl,hl
        ret c   
        add a,a
        call z,.getbitexx
        jr nc,.lenok
        add a,a
        call z,.getbitexx
        adc hl,hl
        ret c  
        add a,a
        call z,.getbitexx
        jr c,.lus
.lenok:  inc hl
	exx
        ld c,(hl)
        inc hl
        ld b,0
        bit 7,c
        jr z,.offsok
        jp (ix)

.mode6:  add a,a
        call z,.getbit
        rl b
.mode5:  add a,a
        call z,.getbit
        rl b
.mode4:  add a,a
        call z,.getbit
        rl b
.mode3:  add a,a
        call z,.getbit
        rl b
.mode2:  add a,a
        call z,.getbit
        rl b
        add a,a
        call z,.getbit
        jr nc,.offsok
        or a
        inc b
        res 7,c
.offsok: inc bc
        push hl
	exx
        push hl
	exx
        ld l,e
        ld h,d
        sbc hl,bc
        pop bc
        ex af,af'
.loop2: 
        call nmi_off
        call RDVRM              ; unpack
        ex de,hl
        call WRTVRM
        ex de,hl        ; 4
        call nmi_on
        inc hl          ; 6
        inc de          ; 6
        dec bc          ; 6
        ld a,b          ; 4
        or c            ; 4
        jr nz,.loop2     ; 10
        ex af,af'
        pop hl
        jp (iy)

.getbit: ld a,(hl)
        inc hl
	rla
	ret

.getbitexx:
	exx
        ld a,(hl)
        inc hl
	exx
	rla
	ret

.modes:
        dw      .offsok
        dw      .mode2
        dw      .mode3
        dw      .mode4
        dw      .mode5
        dw      .mode6

    endif

START:
    if SVI+SG1000+SMS
	im 1
    endif
    if SMS
      if FM_SUPPORT
	ld a,7
	ld ($fffe),a
	call sms_detect_fm
      endif
	ld a,1
	ld ($fffe),a
    endif
    if MEMOTECH
Z80_CTC:	equ $08
    endif
    if EINSTEIN
Z80_CTC:	equ $28
    endif

    if EINSTEIN+MEMOTECH
	di
	im 2
	ld a,rom_start>>8
	ld i,a
	ld a,$03	; Reset Z80 CTC
	out (Z80_CTC+0),a
	out (Z80_CTC+1),a
	out (Z80_CTC+2),a
	out (Z80_CTC+3),a
	out (Z80_CTC+0),a
	out (Z80_CTC+1),a
	out (Z80_CTC+2),a
	out (Z80_CTC+3),a
	ld a,$08	; Interrupt vector offset
	out (Z80_CTC+0),a	
    endif
    if MEMOTECH
	ld a,$25	; Disable channel 2 interrupt.
	out (Z80_CTC+2),a
	ld a,$9c
	out (Z80_CTC+2),a
	ld a,$25	; Disable channel 1 interrupt.
	out (Z80_CTC+1),a
	ld a,$9c
	out (Z80_CTC+1),a
	ld a,$c5	; Enable channel 0 interrupt (VDP).
	out (Z80_CTC+0),a
	ld a,$01
	out (Z80_CTC+0),a
    endif
    if SORD
	ld hl,$186c	; Disable handling of CTC Channel 1 interruption.
	ld ($7002),hl
	ld hl,$7040
	set 0,(hl)	; Avoid BIOS VDP handling.
    endif
    if SVI
	ld e,$00
	ld a,$08
	call WRTPSG
	ld a,$09
	call WRTPSG
	ld a,$0A
	call WRTPSG
	ld a,$07
	ld e,$b8
	call WRTPSG
	ld a,$92	; Setup 8255 for keyboard/joystick reading.
	out ($97),a
    endif
    if SG1000+SMS
	; Contributed by SiRioKD
	ld a,$9F	; Turn off PSG
	out (PSG),a
	ld a,$BF	
	out (PSG),a
	ld a,$DF
	out (PSG),a
	ld a,$FF
	out (PSG),a	
	ld a,$92	; Setup 8255 for SC3000.
	out ($df),a
    endif
    if SG1000+SMS+SVI
	; Wait for VDP ready (around 1000 ms)
	ld b,11
	ld de,$FFFF
.delay1:
	ld hl,$39DE
.delay2:
	add hl,de
	jr c,.delay2
	djnz .delay1
    else
	di
      if COLECO_SPINNER
        im 1
      endif
	ld sp,STACK
    endif
    if NABU
	im 2
	ld a,nabu_int>>8
	ld i,a
	ld a,$03	; Disable ROM
	out ($00),a
	ld a,$07
	out ($41),a
	ld a,$78	; Setup output ports and mixer.
	out ($40),a
	ld a,$0e
	out ($41),a
	ld a,$30	; Enable video and keyboard.
	out ($40),a
    endif
    if PV2000
	ld hl,nmi_handler
	ld ($7499),hl
	ld a,(VDPR+1)
	ld bc,$8201
	call WRTVDP
	ld a,(VDPR+1)
	ld bc,$8201
	call WRTVDP
    else
	in a,(VDPR+1)
	ld bc,$8201
	call WRTVDP
	in a,(VDPR+1)
	ld bc,$8201
	call WRTVDP
    endif
  if CVBASIC_BANK_SWITCHING
    if COLECO
	ld a,($ffc0)	; Megacart
    endif
    if SG1000+SMS
        ld a,1		; Sega mapper
        ld ($fffe),a
    endif
    if MSX
      if KONAMI
        ld a,1	
        ld ($6000),a
        inc a
        ld ($8000),a
        inc a	
        ld ($a000),a
      else
        ld a,1		; ASCII 16K
        ld ($7000),a
      endif
    endif
  endif
    if MEMOTECH+EINSTEIN+NABU
	ld ix,(lfsr)
	ld hl,ram_start
	ld de,ram_start+1
	ld bc,ram_end-ram_start-1
	ld (hl),0
	ldir
	ld (lfsr),ix
    endif
    if MSX+SVI+SMS
	ld ix,(lfsr)
      if SMS
        ld iy,(fm_slot)
      endif
	ld hl,BASE_RAM
	ld de,BASE_RAM+1
	ld bc,RAM_SIZE-1
	ld (hl),0
	ldir
      if SMS
        ld (fm_slot),iy
      endif
	ld (lfsr),ix
    endif
    if COLECO+SG1000+SORD+PENCIL+PV2000
	ld hl,(lfsr)	; Save RAM trash for random generator.
	ld de,BASE_RAM
	xor a
	ld (de),a
	inc de
      if PV2000
        bit 7,d		; 2.5K of RAM
      endif
      if PENCIL
        bit 3,d		; 2K of RAM
      endif
      if COLECO+SG1000+SORD-PENCIL
	bit 2,d		; 1K of RAM
      endif
	jp z,$-4
	ld (lfsr),hl
    endif

    if SGM
WRITE_REGISTER:	equ $1fd9
FILL_VRAM:	equ $1f82
WRITE_VRAM:	equ $1fdf

        ld b,$00	; First step.
.0:     ld hl,$2000	; RAM at $2000.
.1:     ld (hl),h	; Try to write a byte.
        inc h
        jp p,.1		; Repeat until reaching $8000.
        ld h,$20	; Go back at $2000.
.2:     ld a,(hl)	; Read back byte.
        cp h		; Is it correct?
        jr nz,.3	; No, jump.
        inc h
        jp p,.2		; Repeat until reaching $8000.
        jp .4		; Memory valid!

.3:     ld a,$01        ; Enable SGM
        out ($53),a
        inc b
        bit 1,b         ; Already enabled?
        jr z,.0		; No, test RAM again.

        ld bc,$0000
        call WRITE_REGISTER
        ld bc,$0180
        call WRITE_REGISTER
        ld bc,$0206
        call WRITE_REGISTER
        ld bc,$0380
        call WRITE_REGISTER
        ld bc,$0400
        call WRITE_REGISTER
        ld bc,$0536
        call WRITE_REGISTER
        ld bc,$0607
        call WRITE_REGISTER
        ld bc,$070D
        call WRITE_REGISTER
        ld bc,$03F0
        ld de,$00E8 
        ld hl,$158B     ; Note! direct access to Colecovision ROM
        call WRITE_VRAM
        ld hl,$2000
        ld de,32 
        ld a,$FD
        call FILL_VRAM
        ld hl,$1B00
        ld de,128
        ld a,$D1
        call FILL_VRAM
        ld hl,$1800
        ld de,769
        ld a,$20
        call FILL_VRAM
        ld bc,$0020
        ld de,$1980 
        ld hl,.5
        call WRITE_VRAM
        ld bc,$01C0
        call WRITE_REGISTER
        jr $

.5:     db " SUPER GAME MODULE NOT DETECTED "

.4:
	ld ix,(lfsr)
        ld hl,$2000
        ld de,$2001
        ld bc,$5FFF
        ld (hl),0
        ldir
	ld (lfsr),ix
    endif
    if COLECO
	ld a,($0069)
	cp 50
	ld a,1
	jr nz,$+3
	dec a
    endif
    if SG1000+SMS+SVI+SORD+PV2000+NABU
	ld a,1		; Always NTSC.
    endif
    if MEMOTECH+EINSTEIN
	ld a,0		; Always PAL.
    endif
    if MSX
        call RSLREG
        ld b,1          ; $4000-$7fff
        call get_slot_mapping
	ld (cartridge_slot),a
        ld h,$80
        call ENASLT     ; Map into $8000-$BFFF
      if FM_SUPPORT
        ld a,$ff        ; FM hasn't been discovered.
        ld (fm_slot),a
      if KONAMI
	ld a,14
	ld ($8000),a
	inc a
	ld ($a000),a
      else
	ld a,7
	ld ($7000),a
      endif
	call msx_detect_fm
      if KONAMI
	ld a,2
	ld ($8000),a
	inc a
	ld ($a000),a
      else
	ld a,1
	ld ($7000),a
      endif
      endif
	ld a,($002b)
	cpl
	rlca
	and $01
    endif
	ld (ntsc),a

	call music_init

	xor a
	ld (mode),a
    if SMS
	call mode_4
    else
	call mode_0
    endif

	xor a
	ld (joy1_data),a
	ld (joy2_data),a
    if NABU
        ld (nabu_data0),a
        ld (nabu_data1),a
    endif
	ld a,$0f
	ld (key1_data),a
	ld (key2_data),a
    if NABU
        ld (nabu_data2),a
    endif

    if MSX
	ld hl,nmi_handler
	ld ($fd9b),hl
	ld a,$c3
	ld ($fd9a),a
    endif
    if SORD
	ld hl,nmi_handler
	ld ($7006),hl
    endif
    if COLECO
      if COLECO_SPINNER
        ei
      endif
    endif

	; CVBasic program start.
	; 	'
	; 	' Viboritas (demo for CVBasic)
	; 	'
	; 	' by Oscar Toledo G.
	; 	' https://nanochess.org/
	; 	'
	; 	' Creation date: Oct/1990.
	; 	' Revision date: Feb/29/2024. Ported to CVBasic.
	; 	'
	; 
	; 	' The original game was made in Z80 assembler,
	; 	' you can see it here: https://nanochess.org/viboritas.html
	; 
	; 	' It is easier to understand in CVBasic ;)
	; 
	; 	DEFINE CHAR 128,21,game_bitmaps
	LD HL,128
	PUSH HL
	LD A,21
	LD HL,cvb_GAME_BITMAPS
	CALL define_char
	; 	DEFINE COLOR 128,21,game_colors
	LD HL,128
	PUSH HL
	LD A,21
	LD HL,cvb_GAME_COLORS
	CALL define_color
	; 	DEFINE SPRITE 0,10,game_sprites
	LD HL,0
	PUSH HL
	LD A,10
	LD HL,cvb_GAME_SPRITES
	CALL define_sprite
	; 
	; restart_game:
cvb_RESTART_GAME:
	; 	lives = 2
	LD A,2
	LD (cvb_LIVES),A
	; 	level = 1
	LD A,1
	LD (cvb_LEVEL),A
	; restart_level:
cvb_RESTART_LEVEL:
	; 	WAIT
	DB $76+COLECO_SPINNER*$59
	; 	
	; 	PRINT AT 684,"Lives: ",lives
	LD HL,684
	LD (cursor),HL
	LD HL,cv1
	LD A,7
	CALL print_string
	JR cv2
cv1:
	DB $4c,$69,$76,$65,$73,$3a,$20
cv2:
	LD HL,(cvb_LIVES)
	LD H,0
	CALL print_number
	; 	PRINT AT 745,"nanochess 1990"
	LD HL,745
	LD (cursor),HL
	LD HL,cv3
	LD A,14
	CALL print_string
	JR cv4
cv3:
	DB $6e,$61,$6e,$6f,$63,$68,$65,$73
	DB $73,$20,$31,$39,$39,$30
cv4:
	; 	
	; next_level:
cvb_NEXT_LEVEL:
	; 	GOSUB draw_level
	CALL cvb_DRAW_LEVEL
	; 
	; 	x_player = 8
	LD A,8
	LD (cvb_X_PLAYER),A
	; 	y_player = 16
	LD A,16
	LD (cvb_Y_PLAYER),A
	; 	player_frame = 0
	SUB A
	LD (cvb_PLAYER_FRAME),A
	; 
	; 	x_enemy1 = random(128) + 64
	CALL random
	LD A,L
	AND 127
	ADD A,64
	LD (cvb_X_ENEMY1),A
	; 	y_enemy1 = 56
	LD A,56
	LD (cvb_Y_ENEMY1),A
	; 	enemy1_frame = 24
	LD A,24
	LD (cvb_ENEMY1_FRAME),A
	; 	x_enemy2 = random(128) + 80
	CALL random
	LD A,L
	AND 127
	ADD A,80
	LD (cvb_X_ENEMY2),A
	; 	y_enemy2 = 96
	LD A,96
	LD (cvb_Y_ENEMY2),A
	; 	enemy2_frame = 32
	LD A,32
	LD (cvb_ENEMY2_FRAME),A
	; 	x_enemy3 = random(128) + 48
	CALL random
	LD A,L
	AND 127
	ADD A,48
	LD (cvb_X_ENEMY3),A
	; 	y_enemy3 = 136
	LD A,136
	LD (cvb_Y_ENEMY3),A
	; 	enemy3_frame = 24
	LD A,24
	LD (cvb_ENEMY3_FRAME),A
	; 
	; 	enemy_speed = 0
	SUB A
	LD (cvb_ENEMY_SPEED),A
	; 
	; 	GOSUB start_song
	CALL cvb_START_SONG
	; 
	; game_loop:
cvb_GAME_LOOP:
	; 	WHILE 1
cv5:
	; 		WAIT
	DB $76+COLECO_SPINNER*$59
	; 		GOSUB play_song
	CALL cvb_PLAY_SONG
	; 
	; 		SPRITE 0, y_player - 1, x_player, player_frame, 15
	SUB A
	PUSH AF
	LD A,(cvb_Y_PLAYER)
	DEC A
	PUSH AF
	LD A,(cvb_X_PLAYER)
	PUSH AF
	LD A,(cvb_PLAYER_FRAME)
	PUSH AF
	LD A,15
	CALL update_sprite
	; 		SPRITE 1, y_enemy1 - 1, x_enemy1, enemy1_frame, 14
	LD A,1
	PUSH AF
	LD A,(cvb_Y_ENEMY1)
	DEC A
	PUSH AF
	LD A,(cvb_X_ENEMY1)
	PUSH AF
	LD A,(cvb_ENEMY1_FRAME)
	PUSH AF
	LD A,14
	CALL update_sprite
	; 		SPRITE 2, y_enemy2 - 1, x_enemy2, enemy2_frame, 14
	LD A,2
	PUSH AF
	LD A,(cvb_Y_ENEMY2)
	DEC A
	PUSH AF
	LD A,(cvb_X_ENEMY2)
	PUSH AF
	LD A,(cvb_ENEMY2_FRAME)
	PUSH AF
	LD A,14
	CALL update_sprite
	; 		SPRITE 3, y_enemy3 - 1, x_enemy3, enemy3_frame, 14
	LD A,3
	PUSH AF
	LD A,(cvb_Y_ENEMY3)
	DEC A
	PUSH AF
	LD A,(cvb_X_ENEMY3)
	PUSH AF
	LD A,(cvb_ENEMY3_FRAME)
	PUSH AF
	LD A,14
	CALL update_sprite
	; 
	; 		GOSUB move_player
	CALL cvb_MOVE_PLAYER
	; 
	; 		c = $50 + level * 4
	LD A,(cvb_LEVEL)
	ADD A,A
	ADD A,A
	ADD A,80
	LD (cvb_C),A
	; 		enemy_speed = enemy_speed + c
	LD HL,cvb_ENEMY_SPEED
	ADD A,(HL)
	LD (HL),A
	; 		WHILE enemy_speed >= $40
cv7:
	LD A,(cvb_ENEMY_SPEED)
	CP 64
	JP C,cv8
	; 			enemy_speed = enemy_speed - $40
	LD HL,cvb_ENEMY_SPEED
	LD A,192
	ADD A,(HL)
	LD (HL),A
	; 			GOSUB move_enemies
	CALL cvb_MOVE_ENEMIES
	; 		WEND
	JP cv7
cv8:
	; 		IF cont1.button THEN
	LD A,(joy1_data)
	AND 64
	JP Z,cv9
	; 			IF x_player > 232 AND x_player < 248 AND y_player = 136 THEN
	LD A,(cvb_X_PLAYER)
	CP 248
	LD A,0
	SBC A,A
	LD B,A
	LD A,(cvb_X_PLAYER)
	CP 233
	LD A,255
	ADC A,0
	AND B
	LD B,A
	LD A,(cvb_Y_PLAYER)
	CP 136
	LD A,0
	JR NZ,$+3
	DEC A
	AND B
	JP Z,cv10
	; 				GOSUB sound_off
	CALL cvb_SOUND_OFF
	; 
	; 				FOR c = 1 to 10
	LD A,1
	LD (cvb_C),A
cv11:
	; 					WAIT
	DB $76+COLECO_SPINNER*$59
	; 					SOUND 0, 200 - c * 10, 13
	LD HL,(cvb_C)
	LD H,0
	LD DE,10
	CALL _mul16
	EX DE,HL
	LD HL,200
	OR A
	SBC HL,DE
	LD A,$80
	CALL sn76489_freq
	LD A,13
	LD B,$90
	CALL sn76489_vol
	; 				NEXT c
	LD HL,cvb_C
	INC (HL)
	LD A,(HL)
	CP 11
	JP C,cv11
	; 
	; 				level = level + 1
	LD HL,cvb_LEVEL
	INC (HL)
	; 				IF level = 6 THEN
	LD A,(HL)
	CP 6
	JP NZ,cv12
	; 					GOSUB sound_off
	CALL cvb_SOUND_OFF
	; 					PRINT AT 267," YOU WIN! "
	LD HL,267
	LD (cursor),HL
	LD HL,cv13
	LD A,10
	CALL print_string
	JR cv14
cv13:
	DB $20,$59,$4f,$55,$20,$57,$49,$4e
	DB $21,$20
cv14:
	; 					#c = FRAME
	LD HL,(frame)
	LD (cvb_#C),HL
	; 					DO
cv15:
	; 						WAIT
	DB $76+COLECO_SPINNER*$59
	; 					LOOP WHILE FRAME - #c < 300
	LD HL,(frame)
	LD DE,(cvb_#C)
	OR A
	SBC HL,DE
	LD DE,300
	OR A
	SBC HL,DE
	JP NC,cv17
	JP cv15
cv17:
	; 					level = 1
	LD A,1
	LD (cvb_LEVEL),A
	; 					GOTO restart_level
	JP cvb_RESTART_LEVEL
	; 				END IF
cv12:
	; 				GOTO next_level	
	JP cvb_NEXT_LEVEL
	; 			END IF
cv10:
	; 		END IF
cv9:
	; 		IF ABS(y_player + 1 - y_enemy1) < 8 THEN
	LD HL,(cvb_Y_ENEMY1)
	LD H,0
	EX DE,HL
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	INC HL
	OR A
	SBC HL,DE
	CALL _abs16
	LD DE,8
	OR A
	SBC HL,DE
	JP NC,cv18
	; 			IF ABS(x_player + 1 - x_enemy1) < 8 THEN GOTO player_dies
	LD HL,(cvb_X_ENEMY1)
	LD H,0
	EX DE,HL
	LD HL,(cvb_X_PLAYER)
	LD H,0
	INC HL
	OR A
	SBC HL,DE
	CALL _abs16
	LD DE,8
	OR A
	SBC HL,DE
	JP NC,cv19
	JP cvb_PLAYER_DIES
cv19:
	; 		END IF
cv18:
	; 		IF ABS(y_player + 1 - y_enemy2) < 8 THEN
	LD HL,(cvb_Y_ENEMY2)
	LD H,0
	EX DE,HL
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	INC HL
	OR A
	SBC HL,DE
	CALL _abs16
	LD DE,8
	OR A
	SBC HL,DE
	JP NC,cv20
	; 			IF ABS(x_player + 1 - x_enemy2) < 8 THEN GOTO player_dies
	LD HL,(cvb_X_ENEMY2)
	LD H,0
	EX DE,HL
	LD HL,(cvb_X_PLAYER)
	LD H,0
	INC HL
	OR A
	SBC HL,DE
	CALL _abs16
	LD DE,8
	OR A
	SBC HL,DE
	JP NC,cv21
	JP cvb_PLAYER_DIES
cv21:
	; 		END IF
cv20:
	; 		IF ABS(y_player + 1 - y_enemy3) < 8 THEN
	LD HL,(cvb_Y_ENEMY3)
	LD H,0
	EX DE,HL
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	INC HL
	OR A
	SBC HL,DE
	CALL _abs16
	LD DE,8
	OR A
	SBC HL,DE
	JP NC,cv22
	; 			IF ABS(x_player + 1 - x_enemy3) < 8 THEN GOTO player_dies
	LD HL,(cvb_X_ENEMY3)
	LD H,0
	EX DE,HL
	LD HL,(cvb_X_PLAYER)
	LD H,0
	INC HL
	OR A
	SBC HL,DE
	CALL _abs16
	LD DE,8
	OR A
	SBC HL,DE
	JP NC,cv23
	JP cvb_PLAYER_DIES
cv23:
	; 		END IF
cv22:
	; 	WEND
	JP cv5
cv6:
	; 
	; player_dies:
cvb_PLAYER_DIES:
	; 	GOSUB sound_off
	CALL cvb_SOUND_OFF
	; 
	; 	SOUND 0,640,13
	LD HL,640
	LD A,$80
	CALL sn76489_freq
	LD A,13
	LD B,$90
	CALL sn76489_vol
	; 	SOUND 1,320,13
	LD HL,320
	LD A,$a0
	CALL sn76489_freq
	LD A,13
	LD B,$b0
	CALL sn76489_vol
	; 	SOUND 2,160,13
	LD HL,160
	LD A,$c0
	CALL sn76489_freq
	LD A,13
	LD B,$d0
	CALL sn76489_vol
	; 
	; 	player_frame = 0
	SUB A
	LD (cvb_PLAYER_FRAME),A
	; 	FOR c = 0 TO 30
	LD (cvb_C),A
cv24:
	; 		WAIT
	DB $76+COLECO_SPINNER*$59
	; 		WAIT
	DB $76+COLECO_SPINNER*$59
	; 		player_frame = player_frame XOR 8
	LD HL,cvb_PLAYER_FRAME
	LD A,8
	XOR (HL)
	LD (HL),A
	; 		SPRITE 0, y_player - 1, x_player, player_frame, 15
	SUB A
	PUSH AF
	LD A,(cvb_Y_PLAYER)
	DEC A
	PUSH AF
	LD A,(cvb_X_PLAYER)
	PUSH AF
	LD A,(HL)
	PUSH AF
	LD A,15
	CALL update_sprite
	; 	NEXT c
	LD HL,cvb_C
	INC (HL)
	LD A,(HL)
	CP 31
	JP C,cv24
	; 
	; 	GOSUB sound_off
	CALL cvb_SOUND_OFF
	; 
	; 	DO
cv25:
	; 		WAIT
	DB $76+COLECO_SPINNER*$59
	; 		SOUND 0,200 - y_player,13
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	EX DE,HL
	LD HL,200
	OR A
	SBC HL,DE
	LD A,$80
	CALL sn76489_freq
	LD A,13
	LD B,$90
	CALL sn76489_vol
	; 		player_frame = player_frame XOR 8
	LD HL,cvb_PLAYER_FRAME
	LD A,8
	XOR (HL)
	LD (HL),A
	; 		SPRITE 0, y_player - 1, x_player, player_frame, 15
	SUB A
	PUSH AF
	LD A,(cvb_Y_PLAYER)
	DEC A
	PUSH AF
	LD A,(cvb_X_PLAYER)
	PUSH AF
	LD A,(HL)
	PUSH AF
	LD A,15
	CALL update_sprite
	; 		y_player = y_player + 2
	LD HL,cvb_Y_PLAYER
	INC (HL)
	INC (HL)
	; 	LOOP WHILE y_player < 160
	LD A,(HL)
	CP 160
	JP NC,cv27
	JP cv25
cv27:
	; 
	; 	GOSUB sound_off
	CALL cvb_SOUND_OFF
	; 
	; 	IF lives = 0 THEN
	LD A,(cvb_LIVES)
	AND A
	JP NZ,cv28
	; 		PRINT AT 267," GAME OVER "
	LD HL,267
	LD (cursor),HL
	LD HL,cv29
	LD A,11
	CALL print_string
	JR cv30
cv29:
	DB $20,$47,$41,$4d,$45,$20,$4f,$56
	DB $45,$52,$20
cv30:
	; 		#c = FRAME
	LD HL,(frame)
	LD (cvb_#C),HL
	; 		DO
cv31:
	; 			WAIT
	DB $76+COLECO_SPINNER*$59
	; 		LOOP WHILE FRAME - #c < 300
	LD HL,(frame)
	LD DE,(cvb_#C)
	OR A
	SBC HL,DE
	LD DE,300
	OR A
	SBC HL,DE
	JP NC,cv33
	JP cv31
cv33:
	; 		GOTO restart_game
	JP cvb_RESTART_GAME
	; 	END IF
cv28:
	; 	lives = lives - 1
	LD HL,cvb_LIVES
	DEC (HL)
	; 	GOTO restart_level
	JP cvb_RESTART_LEVEL
	; 
	; 	'
	; 	' Draw the current level.
	; 	'
	; draw_level:	PROCEDURE
cvb_DRAW_LEVEL:
	; 
	; 	' Get the base character to draw the level.
	; 	base_character = 128 + (level - 1) * 4
	LD A,(cvb_LEVEL)
	DEC A
	ADD A,A
	ADD A,A
	ADD A,128
	LD (cvb_BASE_CHARACTER),A
	; 
	; 	' Draw the background.
	; 	FOR #c = $1800 TO $1a7c STEP 4
	LD HL,6144
	LD (cvb_#C),HL
cv34:
	; 		VPOKE #c, base_character
	LD HL,(cvb_#C)
	LD A,(cvb_BASE_CHARACTER)
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 		VPOKE #c + 1, base_character
	LD HL,(cvb_#C)
	INC HL
	LD A,(cvb_BASE_CHARACTER)
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 		VPOKE #c + 2, base_character
	LD HL,(cvb_#C)
	INC HL
	INC HL
	LD A,(cvb_BASE_CHARACTER)
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 		VPOKE #c + 3, base_character + 1.
	LD HL,(cvb_#C)
	INC HL
	INC HL
	INC HL
	LD A,(cvb_BASE_CHARACTER)
	INC A
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 	NEXT #c
	LD HL,(cvb_#C)
	LD DE,4
	ADD HL,DE
	LD (cvb_#C),HL
	LD DE,6781
	OR A
	SBC HL,DE
	JP C,cv34
	; 
	; 	' Draw over the floors.
	; 	FOR #c = $1880 TO $1A60 STEP 160
	LD HL,6272
	LD (cvb_#C),HL
cv35:
	; 		FOR #d = #c TO #c + 31
	LD HL,(cvb_#C)
	LD (cvb_#D),HL
cv36:
	; 			VPOKE #d, base_character + 2.
	LD HL,(cvb_#D)
	LD A,(cvb_BASE_CHARACTER)
	ADD A,2
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 		NEXT #d
	LD HL,(cvb_#D)
	INC HL
	LD (cvb_#D),HL
	LD HL,(cvb_#C)
	LD DE,31
	ADD HL,DE
	LD DE,(cvb_#D)
	OR A
	SBC HL,DE
	JP NC,cv36
	; 	NEXT #c
	LD HL,(cvb_#C)
	LD DE,160
	ADD HL,DE
	LD (cvb_#C),HL
	LD DE,6753
	OR A
	SBC HL,DE
	JP C,cv35
	; 
	; 	' Draw the ladders.
	; 	ladders = 6 - level
	LD HL,(cvb_LEVEL)
	LD H,0
	EX DE,HL
	LD HL,6
	OR A
	SBC HL,DE
	LD A,L
	LD (cvb_LADDERS),A
	; 
	; 	FOR #c = $1880 TO $19C0 STEP 160
	LD HL,6272
	LD (cvb_#C),HL
cv37:
	; 		FOR d = 1 TO ladders
	LD A,1
	LD (cvb_D),A
cv38:
	; 			e = RANDOM(28) + 2
	CALL random
	LD DE,28
	CALL _mod16
	LD A,L
	ADD A,2
	LD (cvb_E),A
	; 			VPOKE #c + e, base_character + 3.
	LD HL,(cvb_E)
	LD H,0
	EX DE,HL
	LD HL,(cvb_#C)
	ADD HL,DE
	LD A,(cvb_BASE_CHARACTER)
	ADD A,3
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 			VPOKE #c + e + 32, base_character + 3.
	LD HL,(cvb_E)
	LD H,0
	EX DE,HL
	LD HL,(cvb_#C)
	ADD HL,DE
	LD DE,32
	ADD HL,DE
	LD A,(cvb_BASE_CHARACTER)
	ADD A,3
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 			VPOKE #c + e + 64, base_character + 3.
	LD HL,(cvb_E)
	LD H,0
	EX DE,HL
	LD HL,(cvb_#C)
	ADD HL,DE
	LD DE,64
	ADD HL,DE
	LD A,(cvb_BASE_CHARACTER)
	ADD A,3
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 			VPOKE #c + e + 96, base_character + 3.
	LD HL,(cvb_E)
	LD H,0
	EX DE,HL
	LD HL,(cvb_#C)
	ADD HL,DE
	LD DE,96
	ADD HL,DE
	LD A,(cvb_BASE_CHARACTER)
	ADD A,3
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 			VPOKE #c + e + 128, base_character + 3.
	LD HL,(cvb_E)
	LD H,0
	EX DE,HL
	LD HL,(cvb_#C)
	ADD HL,DE
	LD DE,128
	ADD HL,DE
	LD A,(cvb_BASE_CHARACTER)
	ADD A,3
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 		NEXT d
	LD HL,cvb_D
	INC (HL)
	LD A,(HL)
	LD B,A
	LD A,(cvb_LADDERS)
	CP B
	JP NC,cv38
	; 	NEXT #c
	LD HL,(cvb_#C)
	LD DE,160
	ADD HL,DE
	LD (cvb_#C),HL
	LD DE,6593
	OR A
	SBC HL,DE
	JP C,cv37
	; 
	; 	' Draw the "exit".
	; 	VPOKE $1A5E, 148
	LD HL,6750
	LD A,148
	CALL nmi_off
	CALL WRTVRM
	CALL nmi_on
	; 
	; 	END
	RET
	; 
	; 	'
	; 	' Move the player
	; 	'
	; move_player:	PROCEDURE
cvb_MOVE_PLAYER:
	; 	IF cont1.left THEN
	LD A,(joy1_data)
	AND 8
	JP Z,cv39
	; 		IF y_player % 40 = 16 THEN	' Player aligned on floor
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	LD DE,40
	CALL _mod16
	LD DE,16
	OR A
	SBC HL,DE
	JP NZ,cv40
	; 			IF x_player > 0 THEN x_player = x_player - 1
	LD A,(cvb_X_PLAYER)
	CP 1
	JP C,cv41
	LD HL,cvb_X_PLAYER
	DEC (HL)
cv41:
	; 			IF FRAME AND 4 THEN player_frame = 8 ELSE player_frame = 12
	LD HL,(frame)
	LD A,L
	AND 4
	LD L,A
	LD H,0
	LD A,H
	OR L
	JP Z,cv42
	LD A,8
	LD (cvb_PLAYER_FRAME),A
	JP cv43
cv42:
	LD A,12
	LD (cvb_PLAYER_FRAME),A
cv43:
	; 		END IF
cv40:
	; 	END IF
cv39:
	; 	IF cont1.right THEN
	LD A,(joy1_data)
	AND 2
	JP Z,cv44
	; 		IF y_player % 40 = 16 THEN	' Player aligned on floor
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	LD DE,40
	CALL _mod16
	LD DE,16
	OR A
	SBC HL,DE
	JP NZ,cv45
	; 			IF x_player < 240 THEN x_player = x_player + 1
	LD A,(cvb_X_PLAYER)
	CP 240
	JP NC,cv46
	LD HL,cvb_X_PLAYER
	INC (HL)
cv46:
	; 			IF FRAME AND 4 THEN player_frame = 0 ELSE player_frame = 4
	LD HL,(frame)
	LD A,L
	AND 4
	LD L,A
	LD H,0
	LD A,H
	OR L
	JP Z,cv47
	SUB A
	LD (cvb_PLAYER_FRAME),A
	JP cv48
cv47:
	LD A,4
	LD (cvb_PLAYER_FRAME),A
cv48:
	; 		END IF
cv45:
	; 	END IF
cv44:
	; 	IF cont1.up THEN
	LD A,(joy1_data)
	AND 1
	JP Z,cv49
	; 		IF y_player % 40 = 16 THEN	' Player aligned on floor.
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	LD DE,40
	CALL _mod16
	LD DE,16
	OR A
	SBC HL,DE
	JP NZ,cv50
	; 			column = (x_player + 7) /8
	LD HL,(cvb_X_PLAYER)
	LD H,0
	LD DE,7
	ADD HL,DE
	LD A,L
	SRL H
	RRA
	SRL H
	RRA
	SRL H
	RRA
	LD L,A
	LD A,L
	LD (cvb_COLUMN),A
	; 			row = (y_player + 8) / 8
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	LD DE,8
	ADD HL,DE
	LD A,L
	SRL H
	RRA
	SRL H
	RRA
	SRL H
	RRA
	LD L,A
	LD A,L
	LD (cvb_ROW),A
	; 			#c = $1800 + row * 32 + column
	LD HL,(cvb_ROW)
	LD H,0
	ADD HL,HL
	ADD HL,HL
	ADD HL,HL
	ADD HL,HL
	ADD HL,HL
	LD DE,6144
	ADD HL,DE
	EX DE,HL
	LD HL,(cvb_COLUMN)
	LD H,0
	ADD HL,DE
	LD (cvb_#C),HL
	; 			IF VPEEK(#c) = base_character + 3 THEN	' Ladder?
	LD HL,(cvb_BASE_CHARACTER)
	LD H,0
	INC HL
	INC HL
	INC HL
	EX DE,HL
	LD HL,(cvb_#C)
	CALL nmi_off
	CALL RDVRM
	CALL nmi_on
	LD L,A
	LD H,0
	OR A
	SBC HL,DE
	JP NZ,cv51
	; 				y_player = y_player - 1
	LD HL,cvb_Y_PLAYER
	DEC (HL)
	; 			END IF
cv51:
	; 		ELSE
	JP cv52
cv50:
	; 			IF FRAME AND 4 THEN player_frame = 16 ELSE player_frame = 20
	LD HL,(frame)
	LD A,L
	AND 4
	LD L,A
	LD H,0
	LD A,H
	OR L
	JP Z,cv53
	LD A,16
	LD (cvb_PLAYER_FRAME),A
	JP cv54
cv53:
	LD A,20
	LD (cvb_PLAYER_FRAME),A
cv54:
	; 			y_player = y_player - 1
	LD HL,cvb_Y_PLAYER
	DEC (HL)
	; 		END IF
cv52:
	; 	END IF
cv49:
	; 	IF cont1.down THEN
	LD A,(joy1_data)
	AND 4
	JP Z,cv55
	; 		IF y_player % 40 = 16 THEN	' Player aligned on floor.
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	LD DE,40
	CALL _mod16
	LD DE,16
	OR A
	SBC HL,DE
	JP NZ,cv56
	; 			column = (x_player + 7) /8
	LD HL,(cvb_X_PLAYER)
	LD H,0
	LD DE,7
	ADD HL,DE
	LD A,L
	SRL H
	RRA
	SRL H
	RRA
	SRL H
	RRA
	LD L,A
	LD A,L
	LD (cvb_COLUMN),A
	; 			row = (y_player + 16) / 8
	LD HL,(cvb_Y_PLAYER)
	LD H,0
	LD DE,16
	ADD HL,DE
	LD A,L
	SRL H
	RRA
	SRL H
	RRA
	SRL H
	RRA
	LD L,A
	LD A,L
	LD (cvb_ROW),A
	; 			#c = $1800 + row * 32 + column
	LD HL,(cvb_ROW)
	LD H,0
	ADD HL,HL
	ADD HL,HL
	ADD HL,HL
	ADD HL,HL
	ADD HL,HL
	LD DE,6144
	ADD HL,DE
	EX DE,HL
	LD HL,(cvb_COLUMN)
	LD H,0
	ADD HL,DE
	LD (cvb_#C),HL
	; 			IF VPEEK(#c) = base_character + 3 THEN	' Ladder?
	LD HL,(cvb_BASE_CHARACTER)
	LD H,0
	INC HL
	INC HL
	INC HL
	EX DE,HL
	LD HL,(cvb_#C)
	CALL nmi_off
	CALL RDVRM
	CALL nmi_on
	LD L,A
	LD H,0
	OR A
	SBC HL,DE
	JP NZ,cv57
	; 				y_player = y_player + 1
	LD HL,cvb_Y_PLAYER
	INC (HL)
	; 			END IF
cv57:
	; 		ELSE
	JP cv58
cv56:
	; 			IF FRAME AND 4 THEN player_frame = 16 ELSE player_frame = 20
	LD HL,(frame)
	LD A,L
	AND 4
	LD L,A
	LD H,0
	LD A,H
	OR L
	JP Z,cv59
	LD A,16
	LD (cvb_PLAYER_FRAME),A
	JP cv60
cv59:
	LD A,20
	LD (cvb_PLAYER_FRAME),A
cv60:
	; 			y_player = y_player + 1
	LD HL,cvb_Y_PLAYER
	INC (HL)
	; 		END IF
cv58:
	; 	END IF
cv55:
	; 	END
	RET
	; 
	; 	'
	; 	' Move the enemies.
	; 	'
	; move_enemies:	PROCEDURE
cvb_MOVE_ENEMIES:
	; 	IF enemy1_frame < 32 THEN
	LD A,(cvb_ENEMY1_FRAME)
	CP 32
	JP NC,cv61
	; 		x_enemy1 = x_enemy1 - 1.
	LD HL,cvb_X_ENEMY1
	DEC (HL)
	; 		IF x_enemy1 = 0 THEN enemy1_frame = 32
	LD A,(HL)
	AND A
	JP NZ,cv62
	LD A,32
	LD (cvb_ENEMY1_FRAME),A
cv62:
	; 	ELSE
	JP cv63
cv61:
	; 		x_enemy1 = x_enemy1 + 1.
	LD HL,cvb_X_ENEMY1
	INC (HL)
	; 		IF x_enemy1 = 240 THEN enemy1_frame = 24
	LD A,(HL)
	CP 240
	JP NZ,cv64
	LD A,24
	LD (cvb_ENEMY1_FRAME),A
cv64:
	; 	END IF
cv63:
	; 	enemy1_frame = (enemy1_frame AND $f8) + (FRAME AND 4)
	LD HL,(frame)
	LD A,L
	AND 4
	LD L,A
	LD H,0
	EX DE,HL
	LD A,(cvb_ENEMY1_FRAME)
	AND 248
	LD L,A
	LD H,0
	ADD HL,DE
	LD A,L
	LD (cvb_ENEMY1_FRAME),A
	; 
	; 	IF enemy2_frame < 32 THEN
	LD A,(cvb_ENEMY2_FRAME)
	CP 32
	JP NC,cv65
	; 		x_enemy2 = x_enemy2 - 1.
	LD HL,cvb_X_ENEMY2
	DEC (HL)
	; 		IF x_enemy2 = 0 THEN enemy2_frame = 32
	LD A,(HL)
	AND A
	JP NZ,cv66
	LD A,32
	LD (cvb_ENEMY2_FRAME),A
cv66:
	; 	ELSE
	JP cv67
cv65:
	; 		x_enemy2 = x_enemy2 + 1.
	LD HL,cvb_X_ENEMY2
	INC (HL)
	; 		IF x_enemy2 = 240 THEN enemy2_frame = 24
	LD A,(HL)
	CP 240
	JP NZ,cv68
	LD A,24
	LD (cvb_ENEMY2_FRAME),A
cv68:
	; 	END IF
cv67:
	; 	enemy2_frame = (enemy2_frame AND $f8) + (FRAME AND 4)
	LD HL,(frame)
	LD A,L
	AND 4
	LD L,A
	LD H,0
	EX DE,HL
	LD A,(cvb_ENEMY2_FRAME)
	AND 248
	LD L,A
	LD H,0
	ADD HL,DE
	LD A,L
	LD (cvb_ENEMY2_FRAME),A
	; 
	; 	IF enemy3_frame < 32 THEN
	LD A,(cvb_ENEMY3_FRAME)
	CP 32
	JP NC,cv69
	; 		x_enemy3 = x_enemy3 - 1.
	LD HL,cvb_X_ENEMY3
	DEC (HL)
	; 		IF x_enemy3 = 0 THEN enemy3_frame = 32
	LD A,(HL)
	AND A
	JP NZ,cv70
	LD A,32
	LD (cvb_ENEMY3_FRAME),A
cv70:
	; 	ELSE
	JP cv71
cv69:
	; 		x_enemy3 = x_enemy3 + 1.
	LD HL,cvb_X_ENEMY3
	INC (HL)
	; 		IF x_enemy3 = 240 THEN enemy3_frame = 24
	LD A,(HL)
	CP 240
	JP NZ,cv72
	LD A,24
	LD (cvb_ENEMY3_FRAME),A
cv72:
	; 	END IF
cv71:
	; 	enemy3_frame = (enemy3_frame AND $f8) + (FRAME AND 4)
	LD HL,(frame)
	LD A,L
	AND 4
	LD L,A
	LD H,0
	EX DE,HL
	LD A,(cvb_ENEMY3_FRAME)
	AND 248
	LD L,A
	LD H,0
	ADD HL,DE
	LD A,L
	LD (cvb_ENEMY3_FRAME),A
	; 	END
	RET
	; 
	; game_bitmaps:
cvb_GAME_BITMAPS:
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	DB $ff,$ff,$ff,$ff,$ff,$ff,$ff,$ff
	; 
	; 	BITMAP "XXX..XXX"
	; 	BITMAP "XXX..XXX"
	; 	BITMAP "XXX..XXX"
	; 	BITMAP "XXX..XXX"
	; 	BITMAP "XXX..XXX"
	; 	BITMAP "XXX..XXX"
	; 	BITMAP "XXX..XXX"
	; 	BITMAP "XXX..XXX"
	DB $e7,$e7,$e7,$e7,$e7,$e7,$e7,$e7
	; 
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "........"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "........"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	DB $ff,$ff,$00,$ff,$ff,$00,$ff,$ff
	; 
	; 	BITMAP ".X....X."
	; 	BITMAP ".X....X."
	; 	BITMAP ".XXXXXX."
	; 	BITMAP ".X....X."
	; 	BITMAP ".X....X."
	; 	BITMAP ".XXXXXX."
	; 	BITMAP ".X....X."
	; 	BITMAP ".X....X."
	DB $42,$42,$7e,$42,$42,$7e,$42,$42
	; 
	; 	BITMAP "XXXXXXX."
	; 	BITMAP "X.....X."
	; 	BITMAP "X.XXX.X."
	; 	BITMAP "X.X.X.X."
	; 	BITMAP "X.XXX.X."
	; 	BITMAP "X.....X."
	; 	BITMAP "XXXXXXX."
	; 	BITMAP "........"
	DB $fe,$82,$ba,$aa,$ba,$82,$fe,$00
	; 
	; 	BITMAP "X.XXX.X."
	; 	BITMAP "X.XXX.X."
	; 	BITMAP "X.XXX.X."
	; 	BITMAP "X.XXX.X."
	; 	BITMAP "X.XXX.X."
	; 	BITMAP "X.XXX.X."
	; 	BITMAP "X.XXX.X."
	; 	BITMAP "X.XXX.X."
	DB $ba,$ba,$ba,$ba,$ba,$ba,$ba,$ba
	; 
	; 	BITMAP "XXX.XXX."
	; 	BITMAP "........"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "........"
	; 	BITMAP "........"
	; 	BITMAP "........"
	DB $ee,$00,$ff,$ff,$ff,$00,$00,$00
	; 
	; 	BITMAP ".X....X."
	; 	BITMAP ".X....X."
	; 	BITMAP ".XXXXXX."
	; 	BITMAP ".X....X."
	; 	BITMAP ".X....X."
	; 	BITMAP ".XXXXXX."
	; 	BITMAP ".X....X."
	; 	BITMAP ".X....X."
	DB $42,$42,$7e,$42,$42,$7e,$42,$42
	; 
	; 	BITMAP "XXX.XXXX"
	; 	BITMAP "XXX.XXXX"
	; 	BITMAP "XXX.XXXX"
	; 	BITMAP "........"
	; 	BITMAP "XXXXXXX."
	; 	BITMAP "XXXXXXX."
	; 	BITMAP "XXXXXXX."
	; 	BITMAP "........"
	DB $ef,$ef,$ef,$00,$fe,$fe,$fe,$00
	; 
	; 	BITMAP ".XXXXXX."
	; 	BITMAP ".XXXXXX."
	; 	BITMAP ".XXXXXX."
	; 	BITMAP "........"
	; 	BITMAP ".XX.XXX."
	; 	BITMAP ".XX.XXX."
	; 	BITMAP ".XX.XXX."
	; 	BITMAP "........"
	DB $7e,$7e,$7e,$00,$6e,$6e,$6e,$00
	; 
	; 	BITMAP "........"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "X.X.X.X."
	; 	BITMAP ".X...X.."
	; 	BITMAP "........"
	; 	BITMAP "........"
	; 	BITMAP "........"
	DB $00,$ff,$ff,$aa,$44,$00,$00,$00
	; 
	; 	BITMAP ".X....X."
	; 	BITMAP ".X....X."
	; 	BITMAP ".XXXXXX."
	; 	BITMAP ".X....X."
	; 	BITMAP ".X....X."
	; 	BITMAP ".XXXXXX."
	; 	BITMAP ".X....X."
	; 	BITMAP ".X....X."
	DB $42,$42,$7e,$42,$42,$7e,$42,$42
	; 
	; 	BITMAP "XXX.XXX."
	; 	BITMAP "XXX.XXX."
	; 	BITMAP "XXX.XXX."
	; 	BITMAP "........"
	; 	BITMAP "XXX.XXX."
	; 	BITMAP "XXX.XXX."
	; 	BITMAP "XXX.XXX."
	; 	BITMAP "........"
	DB $ee,$ee,$ee,$00,$ee,$ee,$ee,$00
	; 
	; 	BITMAP ".X......"
	; 	BITMAP "..XX...."
	; 	BITMAP "....XX.."
	; 	BITMAP "......XX"
	; 	BITMAP "....XX.."
	; 	BITMAP "..XX...."
	; 	BITMAP ".X......"
	; 	BITMAP ".X......"
	DB $40,$30,$0c,$03,$0c,$30,$40,$40
	; 
	; 	BITMAP "........"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "........"
	; 	BITMAP "X.X.X.X."
	; 	BITMAP ".X.X.X.X"
	; 	BITMAP "........"
	; 	BITMAP "XXXXXXXX"
	; 	BITMAP "........"
	DB $00,$ff,$00,$aa,$55,$00,$ff,$00
	; 
	; 	BITMAP "X......X"
	; 	BITMAP "X......X"
	; 	BITMAP "XX....XX"
	; 	BITMAP "X.XXXX.X"
	; 	BITMAP "X......X"
	; 	BITMAP "X......X"
	; 	BITMAP "XX....XX"
	; 	BITMAP "X.XXXX.X"
	DB $81,$81,$c3,$bd,$81,$81,$c3,$bd
	; 
	; 	BITMAP "X......X"
	; 	BITMAP ".X.XX..."
	; 	BITMAP "..XX.XXX"
	; 	BITMAP ".X...XXX"
	; 	BITMAP "..XXX..X"
	; 	BITMAP "..X..XXX"
	; 	BITMAP ".X..X..X"
	; 	BITMAP "..X..XXX"
	DB $81,$58,$37,$47,$39,$27,$49,$27
	; 
	; 	BITMAP ".X...XXX"
	; 	BITMAP ".X..X..X"
	; 	BITMAP "..X..XXX"
	; 	BITMAP ".X......"
	; 	BITMAP "..X.X..."
	; 	BITMAP "...X.X.X"
	; 	BITMAP "...X..X."
	; 	BITMAP "..X..XXX"
	DB $47,$49,$27,$40,$28,$15,$12,$27
	; 
	; 	BITMAP "........"
	; 	BITMAP "XXXXXXX."
	; 	BITMAP "XXXXXXX."
	; 	BITMAP "........"
	; 	BITMAP "XXX.XXXX"
	; 	BITMAP "XXX.XXXX"
	; 	BITMAP "........"
	; 	BITMAP "........"
	DB $00,$fe,$fe,$00,$ef,$ef,$00,$00
	; 
	; 	BITMAP "....XX.."
	; 	BITMAP "....XX.."
	; 	BITMAP "...XX..."
	; 	BITMAP "...XX..."
	; 	BITMAP "..XX...."
	; 	BITMAP "..XX...."
	; 	BITMAP "...XX..."
	; 	BITMAP "...XX..."
	DB $0c,$0c,$18,$18,$30,$30,$18,$18
	; 
	; 	BITMAP ".X.X.X.."
	; 	BITMAP "XXXXXXX."
	; 	BITMAP ".X.X.X.."
	; 	BITMAP "XXXXXXX."
	; 	BITMAP ".X.X.X.."
	; 	BITMAP "XXXXXXX."
	; 	BITMAP ".X.X.X.."
	; 	BITMAP "........"
	DB $54,$fe,$54,$fe,$54,$fe,$54,$00
	; 
	; game_colors:
cvb_GAME_COLORS:
	; 	DATA BYTE $CC,$CC,$CC,$CC,$CC,$CC,$CC,$CC
	DB $cc,$cc,$cc,$cc,$cc,$cc,$cc,$cc
	; 	DATA BYTE $21,$21,$21,$21,$21,$21,$21,$21
	DB $21,$21,$21,$21,$21,$21,$21,$21
	; 	DATA BYTE $A1,$A1,$A1,$A1,$A1,$A1,$A1,$A1
	DB $a1,$a1,$a1,$a1,$a1,$a1,$a1,$a1
	; 	DATA BYTE $51,$51,$51,$51,$51,$51,$51,$51
	DB $51,$51,$51,$51,$51,$51,$51,$51
	; 
	; 	DATA BYTE $54,$54,$54,$54,$54,$54,$54,$54
	DB $54,$54,$54,$54,$54,$54,$54,$54
	; 	DATA BYTE $51,$51,$51,$51,$51,$51,$51,$51
	DB $51,$51,$51,$51,$51,$51,$51,$51
	; 	DATA BYTE $F1,$11,$E1,$E1,$E1,$11,$11,$11
	DB $f1,$11,$e1,$e1,$e1,$11,$11,$11
	; 	DATA BYTE $51,$51,$51,$51,$51,$51,$51,$51
	DB $51,$51,$51,$51,$51,$51,$51,$51
	; 
	; 	DATA BYTE $68,$68,$68,$68,$68,$68,$68,$68
	DB $68,$68,$68,$68,$68,$68,$68,$68
	; 	DATA BYTE $81,$81,$81,$81,$81,$81,$81,$81
	DB $81,$81,$81,$81,$81,$81,$81,$81
	; 	DATA BYTE $51,$51,$51,$51,$51,$51,$51,$51
	DB $51,$51,$51,$51,$51,$51,$51,$51
	; 	DATA BYTE $51,$51,$51,$51,$51,$51,$51,$51
	DB $51,$51,$51,$51,$51,$51,$51,$51
	; 
	; 	DATA BYTE $61,$61,$61,$61,$61,$61,$61,$61
	DB $61,$61,$61,$61,$61,$61,$61,$61
	; 	DATA BYTE $A1,$A1,$A1,$A1,$A1,$A1,$A1,$A1
	DB $a1,$a1,$a1,$a1,$a1,$a1,$a1,$a1
	; 	DATA BYTE $F1,$F1,$F1,$51,$51,$F1,$F1,$F1
	DB $f1,$f1,$f1,$51,$51,$f1,$f1,$f1
	; 	DATA BYTE $E1,$E1,$E1,$E1,$E1,$E1,$E1,$E1
	DB $e1,$e1,$e1,$e1,$e1,$e1,$e1,$e1
	; 
	; 	DATA BYTE $86,$86,$86,$86,$86,$86,$86,$86
	DB $86,$86,$86,$86,$86,$86,$86,$86
	; 	DATA BYTE $2C,$2C,$2C,$2C,$2C,$2C,$2C,$2C
	DB $2c,$2c,$2c,$2c,$2c,$2c,$2c,$2c
	; 	DATA BYTE $11,$6E,$6E,$6E,$6E,$6E,$6E,$11
	DB $11,$6e,$6e,$6e,$6e,$6e,$6e,$11
	; 	DATA BYTE $C1,$C1,$C1,$C1,$C1,$C1,$C1,$C1
	DB $c1,$c1,$c1,$c1,$c1,$c1,$c1,$c1
	; 
	; 	DATA BYTE $F1,$F1,$F1,$F1,$F1,$F1,$F1,$F1
	DB $f1,$f1,$f1,$f1,$f1,$f1,$f1,$f1
	; 
	; game_sprites:
cvb_GAME_SPRITES:
	; 	BITMAP "................"
	; 	BITMAP ".......X.X.X...."
	; 	BITMAP ".....X.XXXXX...."
	; 	BITMAP "......XXXXXX...."
	; 	BITMAP ".....XXXXX.X...."
	; 	BITMAP "......XX.XXX...."
	; 	BITMAP ".....XXX...X...."
	; 	BITMAP "...XXXX.XXX....."
	; 	BITMAP "..XX.XXX........"
	; 	BITMAP ".XX..XXXX.XXX..."
	; 	BITMAP ".XXX.XXXX.XXX..."
	; 	BITMAP ".XXX.X.........."
	; 	BITMAP "......XXXX......"
	; 	BITMAP "....XXX.XXXXX..."
	; 	BITMAP "....XXX..XXXXX.."
	; 	BITMAP "....XXXX........"
	DB $00,$01,$05,$03,$07,$03,$07,$1e
	DB $37,$67,$77,$74,$03,$0e,$0e,$0f
	DB $00,$50,$f0,$f0,$d0,$70,$10,$e0
	DB $00,$b8,$b8,$00,$c0,$f8,$7c,$00
	; 
	; 	BITMAP "........X.X.X..."
	; 	BITMAP "......X.XXXXX..."
	; 	BITMAP ".......XXXXXX..."
	; 	BITMAP "......XXXXX.X..."
	; 	BITMAP ".......XX.XXX..."
	; 	BITMAP "......XXX...X..."
	; 	BITMAP "......XX.XXX...."
	; 	BITMAP ".....XXXX......."
	; 	BITMAP ".....XXXXX......"
	; 	BITMAP ".....XX.XXX....."
	; 	BITMAP ".....XX.XXX....."
	; 	BITMAP ".....XXX........"
	; 	BITMAP "......XXXX......"
	; 	BITMAP "......XX........"
	; 	BITMAP "......XXXX......"
	; 	BITMAP "......XXXXX....."
	DB $00,$02,$01,$03,$01,$03,$03,$07
	DB $07,$06,$06,$07,$03,$03,$03,$03
	DB $a8,$f8,$f8,$e8,$b8,$88,$70,$80
	DB $c0,$e0,$e0,$00,$c0,$00,$c0,$e0
	; 
	; 	BITMAP "................"
	; 	BITMAP "....X.X.X......."
	; 	BITMAP "....XXXXX.X....."
	; 	BITMAP "....XXXXXX......"
	; 	BITMAP "....X.XXXXX....."
	; 	BITMAP "....XXX.XX......"
	; 	BITMAP "....X...XXX....."
	; 	BITMAP ".....XXX.XXXX..."
	; 	BITMAP "........XXX.XX.."
	; 	BITMAP "...XXX.XXXX..XX."
	; 	BITMAP "...XXX.XXXX.XXX."
	; 	BITMAP "..........X.XXX."
	; 	BITMAP "......XXXX......"
	; 	BITMAP "...XXXXX.XXX...."
	; 	BITMAP "..XXXXX..XXX...."
	; 	BITMAP "........XXXX...."
	DB $00,$0a,$0f,$0f,$0b,$0e,$08,$07
	DB $00,$1d,$1d,$00,$03,$1f,$3e,$00
	DB $00,$80,$a0,$c0,$e0,$c0,$e0,$78
	DB $ec,$e6,$ee,$2e,$c0,$70,$70,$f0
	; 
	; 	BITMAP "...X.X.X........"
	; 	BITMAP "...XXXXX.X......"
	; 	BITMAP "...XXXXXX......."
	; 	BITMAP "...X.XXXXX......"
	; 	BITMAP "...XXX.XX......."
	; 	BITMAP "...X...XXX......"
	; 	BITMAP "....XXX.XX......"
	; 	BITMAP ".......XXXX....."
	; 	BITMAP "......XXXXX....."
	; 	BITMAP ".....XXX.XX....."
	; 	BITMAP ".....XXX.XX....."
	; 	BITMAP "........XXX....."
	; 	BITMAP "......XXXX......"
	; 	BITMAP "........XX......"
	; 	BITMAP "......XXXX......"
	; 	BITMAP ".....XXXXX......"
	DB $15,$1f,$1f,$17,$1d,$11,$0e,$01
	DB $03,$07,$07,$00,$03,$00,$03,$07
	DB $00,$40,$80,$c0,$80,$c0,$c0,$e0
	DB $e0,$60,$60,$e0,$c0,$c0,$c0,$c0
	; 
	; 	BITMAP "....X.X.X.X....."
	; 	BITMAP ".....XXXXX......"
	; 	BITMAP "....XXXXXXX....."
	; 	BITMAP "....XXXXXXX....."
	; 	BITMAP ".....XXXXX..XXX."
	; 	BITMAP ".....XXXXX..XXX."
	; 	BITMAP "......XXX..XX..."
	; 	BITMAP "....XX...XXX...."
	; 	BITMAP "...XX.XXXX......"
	; 	BITMAP ".XXX............"
	; 	BITMAP ".XXX..XXXX......"
	; 	BITMAP "......X..XX....."
	; 	BITMAP ".....XX...XXX..."
	; 	BITMAP ".....XX...XXXX.."
	; 	BITMAP "...XXXX........."
	; 	BITMAP "..XXXXX........."
	DB $0a,$07,$0f,$0f,$07,$07,$03,$0c
	DB $1b,$70,$73,$02,$06,$06,$1e,$3e
	DB $a0,$c0,$e0,$e0,$ce,$ce,$98,$70
	DB $c0,$00,$c0,$60,$38,$3c,$00,$00
	; 
	; 
	; 	BITMAP ".....X.X.X.X...."
	; 	BITMAP "......XXXXX....."
	; 	BITMAP ".....XXXXXXX...."
	; 	BITMAP ".....XXXXXXX...."
	; 	BITMAP ".XXX..XXXXX....."
	; 	BITMAP ".XXX..XXXXX....."
	; 	BITMAP "...XX..XXX......"
	; 	BITMAP "....XXX...XX...."
	; 	BITMAP "......XXXX.XX..."
	; 	BITMAP "............XXX."
	; 	BITMAP "......XXXX..XXX."
	; 	BITMAP ".....XX..X......"
	; 	BITMAP "...XXX...XX....."
	; 	BITMAP "..XXX....XX....."
	; 	BITMAP ".........XXXX..."
	; 	BITMAP ".........XXXXX.."
	DB $05,$03,$07,$07,$73,$73,$19,$0e
	DB $03,$00,$03,$06,$1c,$38,$00,$00
	DB $50,$e0,$f0,$f0,$e0,$e0,$c0,$30
	DB $d8,$0e,$ce,$40,$60,$60,$78,$7c
	; 
	; 	BITMAP "...XX.XX........"
	; 	BITMAP "..X.XX.X........"
	; 	BITMAP "..X.XX.X........"
	; 	BITMAP "..XX.XX........."
	; 	BITMAP "...XXXXX........"
	; 	BITMAP ".XXXXX.XX......."
	; 	BITMAP "X..XX.XXX......."
	; 	BITMAP "......XXX.....X."
	; 	BITMAP "....XXXX......X."
	; 	BITMAP "...XXXXX.....XX."
	; 	BITMAP "..XXXXX......XX."
	; 	BITMAP "..XXXX......XXX."
	; 	BITMAP "..XXXX..XX..XX.."
	; 	BITMAP "..XXXXXXXXX.XX.."
	; 	BITMAP "...XXXXXXXXXXX.."
	; 	BITMAP "....XXXX..XXX..."
	DB $1b,$2d,$2d,$36,$1f,$7d,$9b,$03
	DB $0f,$1f,$3e,$3c,$3c,$3f,$1f,$0f
	DB $00,$00,$00,$00,$00,$80,$80,$82
	DB $02,$06,$06,$0e,$cc,$ec,$fc,$38
	; 
	; 	BITMAP "................"
	; 	BITMAP "....XX.XX......."
	; 	BITMAP "...X.XX.X......."
	; 	BITMAP "...X.XX.X......."
	; 	BITMAP "...XX.XX........"
	; 	BITMAP "....XXXXX......."
	; 	BITMAP "...XXXX.XX......"
	; 	BITMAP ".X.XXX.XXX......"
	; 	BITMAP ".XX....XXX......"
	; 	BITMAP "....XXXXX....X.."
	; 	BITMAP "...XXXXX....XX.."
	; 	BITMAP "...XXXX.XX..XX.."
	; 	BITMAP "...XXXX.XX.XX..."
	; 	BITMAP "...XXXXXXXXXX..."
	; 	BITMAP "....XXXXX.XXX..."
	; 	BITMAP ".....XXX..XX...."
	DB $00,$0d,$16,$16,$1b,$0f,$1e,$5d
	DB $61,$0f,$1f,$1e,$1e,$1f,$0f,$07
	DB $00,$80,$80,$80,$00,$80,$c0,$c0
	DB $c0,$84,$0c,$cc,$d8,$f8,$b8,$30
	; 
	; 	BITMAP "........XX.XX..."
	; 	BITMAP "........X.XX.X.."
	; 	BITMAP "........X.XX.X.."
	; 	BITMAP ".........XX.XX.."
	; 	BITMAP "........XXXXX..."
	; 	BITMAP ".......XX.XXXXX."
	; 	BITMAP ".......XXX.XX..X"
	; 	BITMAP ".X.....XXX......"
	; 	BITMAP ".X......XXXX...."
	; 	BITMAP ".XX.....XXXXX..."
	; 	BITMAP ".XX......XXXXX.."
	; 	BITMAP ".XXX......XXXX.."
	; 	BITMAP "..XX..XX..XXXX.."
	; 	BITMAP "..XX.XXXXXXXXX.."
	; 	BITMAP "..XXXXXXXXXXX..."
	; 	BITMAP "...XXX..XXXX...."
	DB $00,$00,$00,$00,$00,$01,$01,$41
	DB $40,$60,$60,$70,$33,$37,$3f,$1c
	DB $d8,$b4,$b4,$6c,$f8,$be,$d9,$c0
	DB $f0,$f8,$7c,$3c,$3c,$fc,$f8,$f0
	; 
	; 	BITMAP "................"
	; 	BITMAP ".......XX.XX...."
	; 	BITMAP ".......X.XX.X..."
	; 	BITMAP ".......X.XX.X..."
	; 	BITMAP "........XX.XX..."
	; 	BITMAP ".......XXXXX...."
	; 	BITMAP "......XX.XXXX..."
	; 	BITMAP "......XXX.XXX.X."
	; 	BITMAP "......XXX....XX."
	; 	BITMAP "..X....XXXXX...."
	; 	BITMAP "..XX....XXXXX..."
	; 	BITMAP "..XX..XX.XXXX..."
	; 	BITMAP "...XX.XX.XXXX..."
	; 	BITMAP "...XXXXXXXXXX..."
	; 	BITMAP "...XXX.XXXXX...."
	; 	BITMAP "....XX..XXX....."
	DB $00,$01,$01,$01,$00,$01,$03,$03
	DB $03,$21,$30,$33,$1b,$1f,$1d,$0c
	DB $00,$b0,$68,$68,$d8,$f0,$78,$ba
	DB $86,$f0,$f8,$78,$78,$f8,$f0,$e0
	; 
	; start_song:	PROCEDURE
cvb_START_SONG:
	; 	tick_note = 8
	LD A,8
	LD (cvb_TICK_NOTE),A
	; 	song_note = 47
	LD A,47
	LD (cvb_SONG_NOTE),A
	; 	END
	RET
	; 
	; play_song:	PROCEDURE
cvb_PLAY_SONG:
	; 	tick_note = tick_note + 1.
	LD HL,cvb_TICK_NOTE
	INC (HL)
	; 	IF tick_note = 16. THEN
	LD A,(HL)
	CP 16
	JP NZ,cv73
	; 		tick_note = 0.
	SUB A
	LD (HL),A
	; 		song_note = song_note + 1.
	LD HL,cvb_SONG_NOTE
	INC (HL)
	; 		IF song_note = 48. THEN song_note = 0.
	LD A,(HL)
	CP 48
	JP NZ,cv74
	SUB A
	LD (HL),A
cv74:
	; 		note = song_notes(song_note)
	LD HL,(cvb_SONG_NOTE)
	LD H,0
	LD DE,cvb_SONG_NOTES
	ADD HL,DE
	LD A,(HL)
	LD (cvb_NOTE),A
	; 		SOUND 0, #note_freq(note - 1)
	LD HL,(cvb_NOTE)
	LD H,0
	DEC HL
	ADD HL,HL
	LD DE,cvb_#NOTE_FREQ
	ADD HL,DE
	LD A,(HL)
	INC HL
	LD H,(HL)
	LD L,A
	LD A,$80
	CALL sn76489_freq
	; 	END IF
cv73:
	; 	SOUND 0, , volume_effect(tick_note)
	LD HL,(cvb_TICK_NOTE)
	LD H,0
	LD DE,cvb_VOLUME_EFFECT
	ADD HL,DE
	LD A,(HL)
	LD B,$90
	CALL sn76489_vol
	; 	END
	RET
	; 
	; sound_off:	PROCEDURE
cvb_SOUND_OFF:
	; 	SOUND 0,,0
	SUB A
	LD B,$90
	CALL sn76489_vol
	; 	SOUND 1,,0
	SUB A
	LD B,$b0
	CALL sn76489_vol
	; 	SOUND 2,,0
	SUB A
	LD B,$d0
	CALL sn76489_vol
	; 	SOUND 3,,0
	SUB A
	LD B,$f0
	CALL sn76489_vol
	; 	END
	RET
	; 
	; volume_effect:
cvb_VOLUME_EFFECT:
	; 	DATA BYTE 11,12,13,12,12,11,11,10
	DB $0b,$0c,$0d,$0c,$0c,$0b,$0b,$0a
	; 	DATA BYTE 10,9,9,10,10,9,9,8
	DB $0a,$09,$09,$0a,$0a,$09,$09,$08
	; 
	; song_notes:
cvb_SONG_NOTES:
	; 	DATA BYTE 1,2,3,4,5,4,3,2
	DB $01,$02,$03,$04,$05,$04,$03,$02
	; 	DATA BYTE 1,2,3,4,5,4,3,2
	DB $01,$02,$03,$04,$05,$04,$03,$02
	; 	DATA BYTE 6,4,7,8,9,8,7,4
	DB $06,$04,$07,$08,$09,$08,$07,$04
	; 	DATA BYTE 6,4,7,8,9,8,7,4
	DB $06,$04,$07,$08,$09,$08,$07,$04
	; 	DATA BYTE 3,12,8,10,11,10,8,12
	DB $03,$0c,$08,$0a,$0b,$0a,$08,$0c
	; 	DATA BYTE 6,4,7,8,9,8,7,4
	DB $06,$04,$07,$08,$09,$08,$07,$04
	; 
	; #note_freq:
cvb_#NOTE_FREQ:
	; 	DATA $01AC
	DW $01ac
	; 	DATA $0153
	DW $0153
	; 	DATA $011D
	DW $011d
	; 	DATA $00FE
	DW $00fe
	; 	DATA $00F0
	DW $00f0
	; 	DATA $0140
	DW $0140
	; 	DATA $00D6
	DW $00d6
	; 	DATA $00BE
	DW $00be
	; 	DATA $00B4
	DW $00b4
	; 	DATA $00AA
	DW $00aa
	; 	DATA $00A0
	DW $00a0
	; 	DATA $00E2
	DW $00e2
	;
	; CVBasic epilogue (BASIC compiler for Colecovision)
	;
	; by Oscar Toledo G.
	; https://nanochess.org/
	;
	; Creation date: Feb/27/2024.
	; Revision date: Feb/29/2024. Added joystick, keypad, frame, random, and
	;                             read_pointer variables.
	; Revision date: Mar/04/2024. Added music player.
	; Revision date: Mar/05/2024. Added support for Sega SG1000.
	; Revision date: Mar/12/2024. Added support for MSX.
	; Revision date: Mar/13/2024. Added Pletter decompressor.
	; Revision date: Mar/19/2024. Added support for sprite flicker.
	; Revision date: Apr/11/2024. Added support for Super Game Module.
	; Revision date: Apr/13/2024. Updates LFSR in interruption handler.
	; Revision date: Apr/26/2024. All code moved to cvbasic_prologue.asm so it
	;                             can remain accessible in bank 0 (bank switching).
	; Revision date: Aug/02/2024. Added rom_end label for Memotech.
	; Revision date: Aug/15/2024. Added support for Tatung Einstein.
	; Revision date: Nov/12/2024. Added vdp_status.
	; Revision date: Feb/03/2025. Round final ROM size to 8K multiples.
	; Revision date: Feb/05/2026. Added support for spinners and roller controller
	;                             (Colecovision).
	; Revision date: Jul/14/2026. Added program_fm.
	; Revision date: Jul/20/2026. Moved program_fm to cvbasic_prologue.asm.
	; Revision date: Dec/01/2026. Added write_fm_zero for SMS.
	;

rom_end:

	; ROM final size rounding
    if MSX+COLECO+SG1000+SMS+SVI+SORD
        TIMES (($+$1FFF)&$1e000)-$ DB $ff
    endif
    if MEMOTECH+EINSTEIN+NABU
	; Align following data to a 256-byte page.
        TIMES $100-($&$ff) DB $4f
    endif
    if PV2000
	TIMES $10000-$ DB $ff
    endif
    if SG1000+SMS
      if CVBASIC_BANK_SWITCHING
        forg CVBASIC_BANK_ROM_SIZE*1024-1	; Force final ROM size
	db $ff
      endif
	forg $7FF0
	org $7FF0
	db "TMR SEGA"
	db 0,0
	db 0,0		; Checksum
	db $11,$78	; Product code
	db $00		; Version
	db $4c		; SMS Export + 32KB for checksum
    endif

    if MSX
      if FM_SUPPORT
	;
	; FM driver for MSX
	;
	; by Oscar Toledo G. (nanochess)
	;
	; Creation date: Sep/28/2012. For Mecha-9.
	; Revision date: Mar/07/2026. Adapted for Metro Wars (CVBasic)
	; Revision date: Mar/12/2026. Adapted for release in CVBasic.
	;

	FORG $01FD00
	ORG $BD00

        ; Subroutines from BIOS MSX
CALSLT:         equ $001c       ; Inter-slot call (disables interruptions)
;ENASLT:         equ $0024       ; Enable slot (H=High-byte address, C=Slot)

        ; Subroutines from OPLL ROM
WRTOPL:         equ $4110
INIOPL:         equ $4113

        ;
        ; Detects FM (OPLL)
        ; Carry = Set = FM detected.
        ;         Clear = No FM detected.
        ;
msx_detect_fm:
        ld bc,$0000
.1:     push bc
        ld hl,$fcc1     ; EXPTBL
        ld a,l
        add a,c
        ld l,a
        ld a,(hl)
        and $80
        or c
        call msx_find_fm    ; Search in subslots.
        pop bc
        ret nc          ; Jump if something has been found.
        inc c
        bit 2,c         ; Four slots analyzed?
        jr z,.1         ; No, jump.
        ret

msx_fm_signature_1:     db "APRLOPLL"   ; Internal MSX-Music.
msx_fm_signature_2:     db "PAC2OPLL"   ; FM-Pac cartridge.

msx_find_fm:
        bit 7,a         ; Expanded slot?
        ld b,1          ; No subslots.
        jr z,.1         ; No, jump.
        and $f3
        ld b,4          ; Ok, four subslots.
.1:     ld c,a
.2:     push bc
        ld h,$40
        ld a,c
        call ENASLT
        ld hl,$4018
        push hl
        ld de,msx_fm_signature_1
        ld b,8
.4:     ld a,(de)
        cp (hl)
        jr nz,.5
        inc de
        inc hl
        djnz .4
.5:     pop hl
        jr z,.8         ; Detected? Jump to take note.
        ld de,msx_fm_signature_2
        ld b,8
.6:     ld a,(de)
        cp (hl)
        jr nz,.7
        inc de
        inc hl
        djnz .6
.7:     jr nz,.3        ; Not detected? Jump to next subslot.
.8:     pop bc
        ld a,c          ; Take note of slot.
        ld (fm_slot),a
        push bc
        ld a,1          ; Enable FM.
        ld (fm_enabled),a
.3:
        ; Important! The H register should be $40 here.
        ld a,(cartridge_slot)
        call ENASLT
        pop bc
        ld a,(fm_enabled)
        or a
        ret nz
        ld a,c
        add a,4
        ld c,a
        djnz .2
        scf
        ret

        ; Write a FM register
        ; A = register
        ; E = data
write_fm_zero:
	ld e,0
write_fm:
        jp WRTOPL

        ;
        ; Map FM BIOS 16K in $4000-$7FFF 
        ;
fm_rom_switch:
        di
        ld a,(fm_slot)
        ld h,$40
        jp ENASLT

        ;
        ; Map cartridge in $4000-$7FFF 
        ;
cartridge_rom_switch:
        ld a,(cartridge_slot)
        ld h,$40
        call ENASLT
        ei
        ret

      endif
    endif

    if SMS
      if FM_SUPPORT
	;
	; FM driver for Sega Master System.
	;
	; by Oscar Toledo G. (nanochess)
	;
        ; Creation date: Sep/28/2012. For MSX.
        ; Revision date: Aug/16/2013. Adapted to Sega Master System.
	; Revision date: Mar/12/2026. Adapted to CVBasic.
	FORG $01FD00
	ORG $7D00

        ;
        ; Detect FM (OPLL)
        ;
sms_detect_fm:
        ld a,($c000)
        or $04
        out ($3e),a
        ld bc,$0700
.1:     ld a,b
        and $01
        out ($f2),a
        ld e,a
        in a,($f2)
        and $07
        cp e
        jr nz,.2
        inc c
.2:     djnz .1
        ld a,c
        cp $07
        jr z,.3
        xor a
.3:     and 1
        out ($f2),a
        ld (fm_enabled),a
	dec a	; For compatibility.
        ld (fm_slot),a
        ld a,($c000)
        out ($3e),a
        ret

        ; Write a FM register
        ; A = register
        ; E = data
write_fm_zero:
	ld e,0
write_fm:
        out ($f0),a
        ld a,e
        out ($f1),a
        ex (sp),hl
        ex (sp),hl
        ret

fm_rom_switch:
        di
	ret

cartridge_rom_switch:
        ei
        ret

      endif
    endif

    if MSX+SMS
      if FM_SUPPORT
	;
	; This code cannot be in the area $4000-$7fff
	;

        ;
        ; Play music for FM
        ;
music_generate_fm:
	; Fragments of code in caller.

.0:     ld a,(music_timing)
        and $3f         ; Restarts note time.
        ld (music_note_counter),a
        push hl
	push bc
	push de
        call fm_rom_switch
	ld a,(fm_new)
	or a		; New programmed instrument.
	jr z,.8
	xor a
	ld (fm_new),a
	ld hl,fm_data
	xor a
.10:	push af
	ld e,(hl)
	call write_fm
	inc hl
	pop af
	inc a
	cp $08
	jr nz,.10
.8:
	pop de
	pop bc
        ld a,b
        cp $3f          ; Sustain?
        jr z,.1
        ld a,$10
        call play_fm
.1:     ld a,c          ; Read second voice.
        cp $3f          ; Sustain?
        jr z,.2
        ld b,a
        ld a,$11
        call play_fm
.2:     ld a,d          ; Read third voice.
        cp $3f          ; Sustain?
        jr z,.3
        ld b,a
        ld a,$12
        call play_fm
.3:     push de
	call cartridge_rom_switch
	pop de
        pop hl
        ld a,e          ; Read effect.
        ld (music_drum),a
        xor a
        ld (music_counter_4),a
        inc hl
        inc hl
        inc hl
        ld a,(music_timing)
        and $c0
        jr nz,.14
        inc hl
.14:    ld (music_pointer),hl
        ;
        ; Build extras
        ;
.6:     ld a,(music_drum)    ; Read effect.
        or a            ; Effect happening?
        jr z,.7         ; No, jump.
        call fm_rom_switch
        ld a,(music_drum)    ; Read effect.
        dec a           ; 1 - Long drum.
        jr nz,.5
        ld a,(music_counter_4)
        or a
        ld de,$0e28
        jr z,.9
        cp 3
        ld de,$0e20
        jr z,.9
        jr .4

.5:     dec a           ; 2 - Short drum.
        jr nz,.11
        ld a,(music_counter_4)
        or a
        ld e,$21
        jr z,.9
        cp 3
        ld e,$20
        jr nz,.4
.9:     ld a,$0e
        call write_fm
        jr .4

.12:    cp 2
        jr nz,.9
        ld e,$20
        ld a,$0e
        call write_fm
        ld e,$28
        jr .9

.11:    ;dec a           ; 3 - Roll.
        ;jp nz,.4
        ld a,(music_timing)
        and $3e
        rrca
        ld b,a
        ld a,(music_counter_4)
        ld e,$28
        or a
        jr z,.9
        cp b
        jr z,.12
        ld e,$20
        cp 2
        jr z,.9 
        dec a
        dec a
        cp b
        jr z,.9 
.4:     call cartridge_rom_switch
.7:
        ; Increment time for drum.
        ld hl,music_counter_4
        inc (hl)
        ld hl,music_note_counter
        dec (hl)
        ret

        ;
        ; Play note in FM
        ; A = Voice ($10 - $11 - $12)
        ; B = Instrument + Note.
        ;
play_fm:
        push bc
        push de
        ld c,a          ; Saves base register.
        add a,$10
        push bc
        call write_fm_zero	; Turn off voice if it was turned on.
        pop bc
        ld a,b          ; Read instrument (bits 7-6)
	and $c0
        rlca
        rlca
	ld hl,fm_inst
	add a,l
	ld l,a
	adc a,h
	sub l
	ld h,a
	ld e,(hl)	; Select instrument.

        ld a,c
        add a,$20
        push bc
        call write_fm
        pop bc
        ld a,b          ; Read note.
        and $3f
        ld hl,fm_notes
        add a,a         ; Index into note table.
        add a,l
        ld l,a
        adc a,h
        sub l
        ld h,a
        ld a,c
        ld e,(hl)       ; Get low byte.
        push bc
        push hl
        call write_fm
        pop hl
        pop bc
        inc hl
        ld e,(hl)       ; Get high byte (octave).
        ld a,b
        cpl
        and $c0         ; Is it bass?
        jr nz,.1        ; No, jump.
        ld a,e
        sub 2           ; Lower octave.
        ld e,a
.1:     ld a,b
        and $c0
        cp $40          ; Is it clarinet?
        jr nz,$+4       ; No, jump.
        inc e           ; Higher octave.
        inc e
        ld a,c
        add a,$10
        call write_fm
        pop de
        pop bc
        ret

        ;
        ; Init FM
        ;
init_fm:
        push ix
        push iy
        call fm_rom_switch
    if MSX
        ld hl,$ef00
        call INIOPL
    endif
        ld hl,.0
        ld b,24
.1:     ld e,(hl)
        inc hl
        ld a,(hl)
        inc hl
        call write_fm
        djnz .1
        call cartridge_rom_switch
	ld hl,.2
	ld de,fm_inst
	ld bc,4
	ldir
        pop iy
        pop ix
        ret

.0:     dw $0011        ; Unique programmable instrument (not used)
        dw $0111
        dw $0220
        dw $0320
        dw $04ff
        dw $05b2
        dw $06f4
        dw $07f4
        dw $0e20        ; Enables percussion mode.
        dw $2000        ; Turn off main voices.
        dw $2100
        dw $2200
        dw $2300
        dw $2400
        dw $2500
        dw $1620        ; Set up percussion.
        dw $1750
        dw $18c0
        dw $2605
        dw $2705
        dw $2801
        dw $3600        ;       / Bass Drum (volume for percussion)
        dw $3720        ; Hihat / Snare Drum
        dw $3800        ; Tom   / Top Cymbal

.2:
	db $30	; Piano.
	db $50	; Clarinet.
	db $40	; Flute.
	db $e0	; Clarinet bass.

	;
	; Turn off FM
	;
turn_off_fm:
	ld a,(fm_slot)
	inc a
	ret z
	ld a,(fm_enabled)
	or a
	ret z
        call fm_rom_switch
	LD A,$10+$10
	CALL write_fm_zero
	LD A,$11+$10
	CALL write_fm_zero
	LD A,$12+$10
	CALL write_fm_zero
	CALL cartridge_rom_switch
	RET

fm_notes:
        ; Silence - 0
        dw 0
        ; Octave 2 - 1
        dw $14ad,$14b7,$14c2,$14cd,$14d9,$14e6
        dw $14f4,$1503,$1512,$1522,$1534,$1546
        ; Octave 3 - 13
        dw $16ad,$16b7,$16c2,$16cd,$16d9,$16e6
        dw $16f4,$1703,$1712,$1722,$1734,$1746
        ; Octave 4 - 25
        dw $18ad,$18b7,$18c2,$18cd,$18d9,$18e6
        dw $18f4,$1903,$1912,$1922,$1934,$1946
        ; Octave 5 - 37
        dw $1aad,$1ab7,$1ac2,$1acd,$1ad9,$1ae6
        dw $1af4,$1b03,$1b12,$1b22,$1b34,$1b46
        ; Octave 6 - 49
        dw $1cad,$1cb7,$1cc2,$1ccd,$1cd9,$1ce6
        dw $1cf4,$1d03,$1d12,$1d22,$1d34,$1d46
        ; Octave 7 - 61
        ; Space for two notes more.
      endif
    endif

    if COLECO+SG1000+SMS+MSX+SVI+SORD+PV2000
	org BASE_RAM
    endif
ram_start:

sprites:
    if SMS
	rb 256
    else
	rb 128
    endif
sprite_data:
	rb 4
frame:
	rb 2
read_pointer:
	rb 2
cursor:
	rb 2
lfsr:
	rb 2
    if MSX+SMS
cartridge_slot:
	rb 1
fm_slot:
	rb 1
fm_enabled:
	rb 1
fm_inst:
	rb 4
fm_new:
	rb 1
fm_data:
	rb 8
    endif
mode:
	rb 1	; bit 0: NMI disabled.
		; bit 1: NMI received.
		; bit 2: No sprite flicker.
		; bit 3: Single charset mode.
		; bit 4: MSX2 sprites.
		; bit 5: MSX2 extended modes (MODE 5-8)
    if MSX&2
cls_size:
	rb 2	; Screen length for CLS
msx2_mode:
	rb 1	; Type of color for mode.
msx2_fg_color:
	rb 1	; Current foreground color.
msx2_bk_color:
	rb 1	; Current background color.
    endif
flicker:
	rb 1
joy1_data:
	rb 1
joy2_data:
	rb 1
key1_data:
	rb 1
key2_data:
	rb 1
ntsc:
	rb 1
vdp_status:
	rb 1
    if COLECO
      if COLECO_SPINNER
spinner_data:
        rb 3
      endif
    endif
    if NABU
nabu_data0: rb 1
nabu_data1: rb 1
nabu_data2: rb 1
    endif

    if CVBASIC_MUSIC_PLAYER
music_tick:             rb 1
music_mode:             rb 1

    if CVBASIC_BANK_SWITCHING
music_bank:             rb 1
    endif
music_start:		rb 2
music_pointer:		rb 2
music_playing:		rb 1
music_timing:		rb 1
music_note_counter:	rb 1
music_instrument_1:	rb 1
music_counter_1:	rb 1
music_note_1:		rb 1
music_instrument_2:	rb 1
music_counter_2:	rb 1
music_note_2:		rb 1
music_instrument_3:	rb 1
music_counter_3:	rb 1
music_note_3:		rb 1
music_counter_4:	rb 1
music_drum:		rb 1

audio_freq1:		rb 2
audio_freq2:		rb 2
audio_freq3:		rb 2
audio_noise:		rb 1
audio_mix:		rb 1
audio_vol1:		rb 1
audio_vol2:		rb 1
audio_vol3:		rb 1

audio_control:		rb 1
audio_vol4hw:		rb 1
    endif

    if SGM
	org $2000	; Start for variables.
    endif
cvb_Y_ENEMY1:	rb 1
cvb_Y_ENEMY2:	rb 1
cvb_Y_ENEMY3:	rb 1
cvb_C:	rb 1
cvb_D:	rb 1
cvb_E:	rb 1
cvb_PLAYER_FRAME:	rb 1
cvb_TICK_NOTE:	rb 1
cvb_LIVES:	rb 1
cvb_LEVEL:	rb 1
cvb_ENEMY1_FRAME:	rb 1
cvb_COLUMN:	rb 1
cvb_ENEMY_SPEED:	rb 1
cvb_SONG_NOTE:	rb 1
cvb_ENEMY2_FRAME:	rb 1
cvb_#C:	rb 2
cvb_#D:	rb 2
cvb_BASE_CHARACTER:	rb 1
cvb_X_PLAYER:	rb 1
cvb_ENEMY3_FRAME:	rb 1
cvb_X_ENEMY1:	rb 1
cvb_X_ENEMY2:	rb 1
cvb_X_ENEMY3:	rb 1
cvb_NOTE:	rb 1
cvb_LADDERS:	rb 1
cvb_ROW:	rb 1
cvb_Y_PLAYER:	rb 1
ram_end:
