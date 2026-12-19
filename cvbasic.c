/*
 ** CVBasic
 **
 ** by Oscar Toledo G.
 **
 ** © Copyright 2024-2025 Óscar Toledo G.
 ** https://nanochess.org/
 **
 ** Creation date: Feb/27/2024.
 ** Revision date: Feb/28/2024. Implemented WHILE/WEND, DO/LOOP, FOR/NEXT, and EXIT.
 ** Revision date: Feb/29/2024. Implemented controller support. Added arrays, SOUND,
 **                             RESTORE/READ/DATA. Added small local optimization.
 ** Revision date: Aug/23/2024. Added TI-99/4A.
 ** Revision date: Apr/26/2025. Added Sega Master System.
 ** Revision date: Aug/23/2025. Added NES/Famicom.
  */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "cvbasic.h"
#include "node.h"
#include "driver.h"
#include "cpuz80.h"
#include "cpu6502.h"
#include "cpu9900.h"

#ifdef ASM_LIBRARY_PATH
#define DEFAULT_ASM_LIBRARY_PATH ASM_LIBRARY_PATH
#else
#define DEFAULT_ASM_LIBRARY_PATH ""
#endif

#define VERSION "v0.9.3 Dec/06/2026"

#define TEMPORARY_ASSEMBLER "cvbasic_temporary.asm"

#define FALSE           0
#define TRUE            1

/*
 ** Supported platforms.
 */
enum supported_machine machine;

enum cpu_target target;

/*
 ** Base information about each platform.
 **
 ** Machine name (for command line), extra options, description, canonical name
 ** base address of ram, base address of stack, available ram bytes
 ** vdp port for writing, vdp port for reading, psg port, 1 it uses INT for VDP
 */
struct console consoles[TOTAL_TARGETS] = {
    /*  RAM   STACK    Size  VDP R   VDP W  PSG */
    {"colecovision","",     "Standard Colecovision (1K RAM)",
        "Colecovision", "COLECOVISION",
        0x7000, 0x7400, 0x0400,  0xbe,   0xbe, 0xff, 0, CPU_Z80},
    {"sg1000",  "",         "Sega SG-1000/SC-3000 (1K RAM)",
        "Sega SG-1000/SC-3000", "SG1000",
        0xc000, 0xc400, 0x0400,  0xbe,   0xbe, 0x7f, 1, CPU_Z80},
    {"msx",     "-ram16",   "MSX (8K RAM), use -ram16 for 16K of RAM,\n        use -konami for Konami mapper instead of ASCII16",
        "MSX", "MSX",
        0xe000, 0xf380, 0x1380,  0x98,   0x98, 0,    1, CPU_Z80},
    {"sgm",     "",         "Colecovision with Opcode's Super Game Module",
        "Colecovision with SGM", "SGM",
        0x7c00, 0x8000, 0x5c00,  0xbe,   0xbe, 0xff, 0, CPU_Z80}, /* Note: Real RAM at 0x2000 */
    {"svi",     "",         "Spectravideo SVI-318/328 (16K of RAM)",
        "Spectravideo SVI-318/328", "SVI",
        0xc000, 0xf000, 0x3000,  0x80,   0x84, 0,    1, CPU_Z80},
    {"sord",    "",         "Sord M5 (1K RAM)",
        "Sord M5", "SORD",
        0x7080, 0x7080, 0x0380,  0x10,   0x10, 0x20, 1, CPU_Z80},
    {"memotech","-cpm",     "Memotech MTX (64K RAM), generates .run files, use -cpm for .com files",
        "Memotech MTX", "MEMOTECH",
        0,      0xa000, 0,       0x01,   0x01, 0x06, 1, CPU_Z80},
    {"creativision","-rom16","Vtech Creativision (Dick Smith's Wizzard/Laser 2001), 6502+1K RAM.",
        "Creativision/Wizzard", "CREATIVISION",
        0x0050, 0x017f, 0x0400,  0,      0,    0,    1, CPU_6502},
    {"pencil",  "-ram16",         "Soundic/Hanimex Pencil II (2K RAM), use -ram16 for 18K of RAM",
        "Soundic Pencil II", "PENCIL",
        0x6000, 0x6800, 0x0800,  0xbe,   0xbe, 0xff, 0, CPU_Z80},
    {"einstein","",         "Tatung Einstein, generates .com files",
        "Tatung Einstein", "EINSTEIN",
        0,      0xa000, 0,       0x08,   0x08, 0,    0, CPU_Z80},
    {"pv2000",  "",         "Casio PV-2000",
        "Casio PV-2000", "PV2000",
        0x7600, 0x8000, 0x0a00,0x4000, 0x4000, 0x40, 0, CPU_Z80},
    {"ti994a",  "",         "Texas Instruments TI-99/4A (32K RAM). Support by tursilion",
        "TI-99/4A (support by tursilion)", "TI994A",
        0x2080, 0x4000, 0x1f80, 0x8800, 0x8c00,0xff, 1, CPU_9900},
    {"nabu",    "-cpm",     "NABU PC (64K RAM)",
        "Nabu PC", "NABU",
        0,      0xe000, 0,       0xa0,   0xa0, 0,    1, CPU_Z80},
    /*
    ** For Sega Master System the stack cannot start at $e000, because
    ** when using Bank Switching writing to $fffd-$ffff destroys $dffd-$dfff
    */
    {"sms",     "",         "Sega Master System (8K RAM)",
        "Sega Master System", "SMS",
        0xc000, 0xdff0, 0x1ff0,  0xbe,   0xbe, 0x7f, 1, CPU_Z80},
    {"gamegear","",         "Sega Game Gear (8K RAM)",
        "Sega Game Gear", "GAMEGEAR",
        0xc000, 0xdff0, 0x1ff0,  0xbe,   0xbe, 0x7f, 1, CPU_Z80},
    {"nes",     "",         "NES/Famicom (2K RAM)",
        "NES/Famicom", "NES",
        0x0050, 0x01ff, 0x0800,  0,      0,    0,    1, CPU_6502},
    {"msx2",    "-ram16",   "MSX2 (8K RAM), use -ram16 for 16K of RAM,\n        use -konami for Konami mapper instead of ASCII16",
        "MSX2", "MSX2",
        0xe000, 0xf380, 0x1380,  0x98,   0x98, 0,    1, CPU_Z80},
};

/*
 ** Modules used by the compilation.
 */
struct modules module;

static int err_code;

static char library_path[4096] = DEFAULT_ASM_LIBRARY_PATH;
static char path[4096];

static int last_is_return;
static int music_used;
static int compression_used;
static int spinner_used;
static int bank_switching;
static int bank_rom_size;
static int bank_current;
static int bank_konami;
static int game_gear;           /* Suboption for SMS */

static char current_file[MAX_LINE_SIZE];
static int current_line;
static FILE *input;
FILE *output;           /* Used by Z80.c */

static int line_pos;
static int line_size;
static int line_start;
static char line[MAX_LINE_SIZE];

int next_local = 1;

static int option_explicit;
static int option_warnings;
static int option_fm;

static enum lexical_component {
    C_END, C_NAME,
    C_STRING, C_LABEL, C_NUM,
    C_ASSIGN,
    C_EQUAL, C_NOTEQUAL, C_LESS, C_LESSEQUAL, C_GREATER, C_GREATEREQUAL,
    C_PLUS, C_MINUS, C_MUL, C_DIV, C_MOD,
    C_LPAREN, C_RPAREN, C_COLON, C_PERIOD, C_COMMA,
    C_ERR} lex;
static int value;
static char global_label[MAX_LINE_SIZE];
static char name[MAX_LINE_SIZE];
static int name_size;
static char assigned[MAX_LINE_SIZE];

char temp[MAX_LINE_SIZE];

static struct label *label_hash[HASH_PRIME];

static struct label *array_hash[HASH_PRIME];

static struct label *inside_proc;
static struct label *frame_drive;
static struct label *line_drive;
static struct label *pause_drive;

struct signedness {
    struct signedness *next;
    int sign;
    char name[1];
};

struct constant {
    struct constant *next;
    int value;
    char name[1];
};

static struct signedness *signed_hash[HASH_PRIME];

static struct constant *constant_hash[HASH_PRIME];

static struct label *function_hash[HASH_PRIME];

struct macro {
    struct macro *next;
    int total_arguments;
    int in_use;
    struct macro_def *definition;
    int length;
    int max_length;
    char name[1];
};

struct macro_arg {
    struct macro_def *definition;
    int length;
    int max_length;
};

struct macro_def {
    enum lexical_component lex;
    int value;
    char *name;
};

static struct macro *macro_hash[HASH_PRIME];

static struct macro_arg accumulated;

int replace_macro(void);
struct node *process_usr(int);

int optimized;

void check_for_macro(void);
struct node *evaluate_level_0(int *);
struct node *evaluate_level_1(int *);
struct node *evaluate_level_2(int *);
struct node *evaluate_level_3(int *);
struct node *evaluate_level_4(int *);
struct node *evaluate_level_5(int *);
struct node *evaluate_level_6(int *);
struct node *evaluate_level_7(int *);

/*
** Representation for a loop
*/
struct loop {
    struct loop *next;
    enum {NESTED_FOR, NESTED_WHILE, NESTED_IF, NESTED_DO, NESTED_DO_LOOP, NESTED_SELECT} type;
    struct node *step;
    struct node *final;
    int label_loop;     /* Main label, in C this would be destination for 'continue' */
    int label_exit;     /* Exit label, in C this would be destination for 'break' */
    char var[1];
};

static struct loop *loops;

static unsigned char bitmap[128];
static int bitmap_byte;

/*
 ** NES definitions
 */
#define CHRROM_PAGE   8192

static int current_chrrom;
static int chrrom_pointer;
static int chrrom_size;
static unsigned char *chrrom_data;
static int nes_nametable;

void reset_chrrom(unsigned char *);

void reset_chrrom(unsigned char *page)
{
    /*
     ** Font for NES/Famicom, because it doesn't provide an ASCII charset.
     **
     ** My personal font for TMS9928.
     **
     ** Patterned after the TMS9928 programming manual 6x8 letters
     ** with better lowercase letters, also I made a proper
     ** AT sign.
     */
    unsigned char font[] = {
        0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,    // 0x20 space
        0x20,0x20,0x20,0x20,0x20,0x00,0x20,0x00,    // 0x21 !
        0x50,0x50,0x50,0x00,0x00,0x00,0x00,0x00,    // 0x22 "
        0x50,0x50,0xf8,0x50,0xf8,0x50,0x50,0x00,    // 0x23 #
        0x20,0x78,0xa0,0x70,0x28,0xf0,0x20,0x00,    // 0x24 $
        0xc0,0xc8,0x10,0x20,0x40,0x98,0x18,0x00,    // 0x25 %
        0x40,0xa0,0x40,0xa0,0xa8,0x90,0x68,0x00,    // 0x26 &
        0x60,0x20,0x40,0x00,0x00,0x00,0x00,0x00,    // 0x27 '
        0x10,0x20,0x40,0x40,0x40,0x20,0x10,0x00,    // 0x28 (
        0x40,0x20,0x10,0x10,0x10,0x20,0x40,0x00,    // 0x29 )
        0x00,0xa8,0x70,0x20,0x70,0xa8,0x00,0x00,    // 0x2a *
        0x00,0x20,0x20,0xf8,0x20,0x20,0x00,0x00,    // 0x2b +
        0x00,0x00,0x00,0x00,0x00,0x60,0x20,0x40,    // 0x2c ,
        0x00,0x00,0x00,0xfc,0x00,0x00,0x00,0x00,    // 0x2d -
        0x00,0x00,0x00,0x00,0x00,0x00,0x60,0x00,    // 0x2e .
        0x00,0x08,0x10,0x20,0x40,0x80,0x00,0x00,    // 0x2f /
        0x70,0x88,0x98,0xa8,0xc8,0x88,0x70,0x00,    // 0x30 0
        0x20,0x60,0x20,0x20,0x20,0x20,0xf8,0x00,    // 0x31 1
        0x70,0x88,0x08,0x10,0x60,0x80,0xf8,0x00,    // 0x32 2
        0x70,0x88,0x08,0x30,0x08,0x88,0x70,0x00,    // 0x33 3
        0x30,0x50,0x90,0x90,0xf8,0x10,0x10,0x00,    // 0x34 4
        0xf8,0x80,0xf0,0x08,0x08,0x08,0xf0,0x00,    // 0x35 5
        0x30,0x40,0x80,0xf0,0x88,0x88,0x70,0x00,    // 0x36 6
        0xf8,0x08,0x10,0x20,0x20,0x20,0x20,0x00,    // 0x37 7
        0x70,0x88,0x88,0x70,0x88,0x88,0x70,0x00,    // 0x38 8
        0x70,0x88,0x88,0x78,0x08,0x10,0x60,0x00,    // 0x39 9
        0x00,0x00,0x00,0x60,0x00,0x60,0x00,0x00,    // 0x3a :
        0x00,0x00,0x00,0x60,0x00,0x60,0x20,0x40,    // 0x3b ;
        0x10,0x20,0x40,0x80,0x40,0x20,0x10,0x00,    // 0x3c <
        0x00,0x00,0xf8,0x00,0xf8,0x00,0x00,0x00,    // 0x3d =
        0x08,0x04,0x02,0x01,0x02,0x04,0x08,0x00,    // 0x3e >
        0x70,0x88,0x08,0x10,0x20,0x00,0x20,0x00,    // 0x3f ?
        0x70,0x88,0x98,0xa8,0x98,0x80,0x70,0x00,    // 0x40 @
        0x20,0x50,0x88,0x88,0xf8,0x88,0x88,0x00,    // 0x41 A
        0xf0,0x88,0x88,0xf0,0x88,0x88,0xf0,0x00,    // 0x42 B
        0x70,0x88,0x80,0x80,0x80,0x88,0x70,0x00,    // 0x43 C
        0xf0,0x88,0x88,0x88,0x88,0x88,0xf0,0x00,    // 0x44 D
        0xf8,0x80,0x80,0xf0,0x80,0x80,0xf8,0x00,    // 0x45 E
        0xf8,0x80,0x80,0xf0,0x80,0x80,0x80,0x00,    // 0x46 F
        0x70,0x88,0x80,0xb8,0x88,0x88,0x70,0x00,    // 0x47 G
        0x88,0x88,0x88,0xf8,0x88,0x88,0x88,0x00,    // 0x48 H
        0x70,0x20,0x20,0x20,0x20,0x20,0x70,0x00,    // 0x49 I
        0x08,0x08,0x08,0x08,0x88,0x88,0x70,0x00,    // 0x4A J
        0x88,0x90,0xa0,0xc0,0xa0,0x90,0x88,0x00,    // 0x4B K
        0x80,0x80,0x80,0x80,0x80,0x80,0xf8,0x00,    // 0x4C L
        0x88,0xd8,0xa8,0xa8,0x88,0x88,0x88,0x00,    // 0x4D M
        0x88,0xc8,0xc8,0xa8,0x98,0x98,0x88,0x00,    // 0x4E N
        0x70,0x88,0x88,0x88,0x88,0x88,0x70,0x00,    // 0x4F O
        0xf0,0x88,0x88,0xf0,0x80,0x80,0x80,0x00,    // 0x50 P
        0x70,0x88,0x88,0x88,0x88,0xa8,0x90,0x68,    // 0x51 Q
        0xf0,0x88,0x88,0xf0,0xa0,0x90,0x88,0x00,    // 0x52 R
        0x70,0x88,0x80,0x70,0x08,0x88,0x70,0x00,    // 0x53 S
        0xf8,0x20,0x20,0x20,0x20,0x20,0x20,0x00,    // 0x54 T
        0x88,0x88,0x88,0x88,0x88,0x88,0x70,0x00,    // 0x55 U
        0x88,0x88,0x88,0x88,0x50,0x50,0x20,0x00,    // 0x56 V
        0x88,0x88,0x88,0xa8,0xa8,0xd8,0x88,0x00,    // 0x57 W
        0x88,0x88,0x50,0x20,0x50,0x88,0x88,0x00,    // 0x58 X
        0x88,0x88,0x88,0x70,0x20,0x20,0x20,0x00,    // 0x59 Y
        0xf8,0x08,0x10,0x20,0x40,0x80,0xf8,0x00,    // 0x5A Z
        0x78,0x60,0x60,0x60,0x60,0x60,0x78,0x00,    // 0x5B [
        0x00,0x80,0x40,0x20,0x10,0x08,0x00,0x00,    // 0x5C backslash
        0xF0,0x30,0x30,0x30,0x30,0x30,0xF0,0x00,    // 0x5D ]
        0x20,0x50,0x88,0x00,0x00,0x00,0x00,0x00,    // 0x5E
        0x00,0x00,0x00,0x00,0x00,0x00,0xf8,0x00,    // 0x5F _
        0x40,0x20,0x10,0x00,0x00,0x00,0x00,0x00,    // 0x60
        0x00,0x00,0x68,0x98,0x88,0x98,0x68,0x00,    // 0x61 a
        0x80,0x80,0xf0,0x88,0x88,0x88,0xf0,0x00,    // 0x62 b
        0x00,0x00,0x78,0x80,0x80,0x80,0x78,0x00,    // 0x63 c
        0x08,0x08,0x68,0x98,0x88,0x98,0x68,0x00,    // 0x64 d
        0x00,0x00,0x70,0x88,0xf8,0x80,0x70,0x00,    // 0x65 e
        0x30,0x48,0x40,0xe0,0x40,0x40,0x40,0x00,    // 0x66 f
        0x00,0x00,0x78,0x88,0x88,0x78,0x08,0x70,    // 0x67 g
        0x80,0x80,0xf0,0x88,0x88,0x88,0x88,0x00,    // 0x68 h
        0x20,0x00,0x60,0x20,0x20,0x20,0x70,0x00,    // 0x69 i
        0x08,0x00,0x18,0x08,0x88,0x88,0x70,0x00,    // 0x6a j
        0x80,0x80,0x88,0x90,0xe0,0x90,0x88,0x00,    // 0x6b k
        0x60,0x20,0x20,0x20,0x20,0x20,0x70,0x00,    // 0x6c l
        0x00,0x00,0xd0,0xa8,0xa8,0xa8,0xa8,0x00,    // 0x6d m
        0x00,0x00,0xb0,0xc8,0x88,0x88,0x88,0x00,    // 0x6e n
        0x00,0x00,0x70,0x88,0x88,0x88,0x70,0x00,    // 0x6f o
        0x00,0x00,0xf0,0x88,0x88,0x88,0xf0,0x80,    // 0x70 p
        0x00,0x00,0x78,0x88,0x88,0x88,0x78,0x08,    // 0x71 q
        0x00,0x00,0xb8,0xc0,0x80,0x80,0x80,0x00,    // 0x72 r
        0x00,0x00,0x78,0x80,0x70,0x08,0xf0,0x00,    // 0x73 s
        0x20,0x20,0xf8,0x20,0x20,0x20,0x20,0x00,    // 0x74 t
        0x00,0x00,0x88,0x88,0x88,0x98,0x68,0x00,    // 0x75 u
        0x00,0x00,0x88,0x88,0x88,0x50,0x20,0x00,    // 0x76 v
        0x00,0x00,0x88,0xa8,0xa8,0xa8,0x50,0x00,    // 0x77 w
        0x00,0x00,0x88,0x50,0x20,0x50,0x88,0x00,    // 0x78 x
        0x00,0x00,0x88,0x88,0x98,0x68,0x08,0x70,    // 0x79 y
        0x00,0x00,0xf8,0x10,0x20,0x40,0xf8,0x00,    // 0x7a z
        0x18,0x20,0x20,0x40,0x20,0x20,0x18,0x00,    // 0x7b {
        0x20,0x20,0x20,0x20,0x20,0x20,0x20,0x00,    // 0x7c |
        0xc0,0x20,0x20,0x10,0x20,0x20,0xc0,0x00,    // 0x7d }
        0x00,0x00,0x40,0xa8,0x10,0x00,0x00,0x00,    // 0x7e
        0x70,0x70,0x20,0xf8,0x20,0x70,0x50,0x00,    // 0x7f
    };
    int c;
    
    memset(page, 0, CHRROM_PAGE);
    for (c = 0; c < 0x60; c++) {
        memcpy(page + (c + 32) * 16, &font[c * 8], 8);
        memcpy(page + (c + 32) * 16 + 8, &font[c * 8], 8);
    }
}

/*
 ** Prototypes
 */
void emit_error(char *);
void emit_warning(char *);
void bank_finish(void);

int label_hash_value(char *);
struct label *function_search(char *);
struct label *function_add(char *);
struct signedness *signed_search(char *);
struct signedness *signed_add(char *);
struct constant *constant_search(char *);
struct constant *constant_add(char *);
struct label *label_search(char *);
struct label *label_add(char *);
struct label *array_search(char *);
struct label *array_add(char *);
struct macro *macro_search(char *);
struct macro *macro_add(char *);

int lex_skip_spaces(void);
int lex_sneak_peek(void);
void get_lex(void);

void check_for_explicit(char *);
int extend_types(struct node **, int, struct node **, int);
int mix_types(struct node **, int, struct node **, int);
struct node *evaluate_save_expression(int, int);
int evaluate_expression(int, int, int);
void accumulated_push(enum lexical_component, int, char *);
void compile_assignment(int);
void compile_statement(int);
void compile_basic(void);
int process_variables(int);

/*
 ** Emit an error
 */
void emit_error(char *string)
{
    fprintf(stderr, "ERROR: %s at line %d (%s)\n", string, current_line, current_file);
    err_code = EXIT_FAILURE;
}

/*
 ** Emit a warning
 */
void emit_warning(char *string)
{
    if (!option_warnings)
        return;
    fprintf(stderr, "Warning: %s at line %d (%s)\n", string, current_line, current_file);
}

/*
 ** Emit info
 */
void emit_info(char *string)
{
    fprintf(stderr, "INFO: %s at line %d (%s)\n", string, current_line, current_file);
}
/*
 ** Finish a bank
 */
void bank_finish(void)
{
    if (machine == SG1000 || machine == SMS) {
        if (bank_current == 0) {
            fprintf(output, "BANK_0_FREE:\tEQU $3fbf-$\n");
            fprintf(output, "\tTIMES $3fbf-$ DB $ff\n");
        } else if (bank_current == 7 && option_fm != 0) {
            fprintf(output, "BANK_%d_FREE:\tEQU $7d00-$\n", bank_current);
            fprintf(output, "\tTIMES $7fbf-$ DB $ff\n");
        } else {
            fprintf(output, "BANK_%d_FREE:\tEQU $7fbf-$\n", bank_current);
            fprintf(output, "\tTIMES $7fbf-$ DB $ff\n");
        }
        fprintf(output, "\tDB $%02x\n", bank_current);
        fprintf(output, "\tTIMES $40 DB $ff\n");
    } else if (machine == MSX || machine == MSX2) {
        if (bank_current == 0) {
            fprintf(output, "BANK_0_FREE:\tEQU $7fff-$\n");
            fprintf(output, "\tTIMES $7fff-$ DB $ff\n");
        } else if (bank_current == 7 && option_fm != 0) {
            fprintf(output, "BANK_%d_FREE:\tEQU $bd00-$\n", bank_current);
            fprintf(output, "\tTIMES $bfff-$ DB $ff\n");
        } else {
            fprintf(output, "BANK_%d_FREE:\tEQU $bfff-$\n", bank_current);
            fprintf(output, "\tTIMES $bfff-$ DB $ff\n");
        }
        fprintf(output, "\tDB $%02x\n", bank_konami ? bank_current * 2 : bank_current);
    } else if (machine == NES) {
        if (bank_current == 0) {
            fprintf(output, "BANK_0_FREE:\tEQU $fffa-$\n");
            fprintf(output, "\tTIMES $fffa-$ DB $ff\n");
        } else {
            fprintf(output, "BANK_%d_FREE:\tEQU $bfff-$\n", bank_current);
            fprintf(output, "\tTIMES $bfff-$ DB $ff\n");
        }
        fprintf(output, "\tDB $%02x\n", (bank_current - 1) & 0x1f);
    } else if (machine == TI994A) {
        if (bank_current == 0) {
            // bank 0 is copied to RAM so is 24k
            fprintf(output, "BANK_0_FREE:\tEQU >fffe-$\n");
            fprintf(output, "\t.rept >fffe-$\n");
            fprintf(output, "\tbyte 255\n");
            fprintf(output, "\t.endr\n");
        } else {
            // other banks are only 8k
            fprintf(output, "BANK_%d_FREE:\tEQU >7ffe-$\n", bank_current);
            fprintf(output, "\t.rept >7ffe-$\n");
            fprintf(output, "\tbyte 255\n");
            fprintf(output, "\t.endr\n");
        }
        // output the bank switch address so it doesn't need to be calculated later
        fprintf(output, "\tdata >%04x\n", (bank_current+2)*2+0x6000);
    } else {
        int c;
        
        if (bank_current == 0) {
            fprintf(output, "BANK_0_FREE:\tEQU $bfbf-$\n");
            fprintf(output, "\tTIMES $bfbf-$ DB $ff\n");
        } else {
            fprintf(output, "BANK_%d_FREE:\tEQU $ffbf-$\n", bank_current);
            fprintf(output, "\tTIMES $ffbf-$ DB $ff\n");
        }
        c = (bank_current - 1) & 0x3f;
        if (bank_rom_size == 128)
            c |= 0xf8;
        else if (bank_rom_size == 256)
            c |= 0xf0;
        else if (bank_rom_size == 512)
            c |= 0xe0;
        else if (bank_rom_size == 1024)
            c |= 0xc0;
        fprintf(output, "\tDB $%02x\n", c);
        fprintf(output, "\tTIMES $40 DB $ff\n");
    }
}

/*
 ** Calculate a hash value for a name
 */
int label_hash_value(char *name)
{
    unsigned int value;
    
    value = 0;
    while (*name) {
        value *= 11;    /* Another prime number */
        value += (unsigned int) *name++;
    }
    return value % HASH_PRIME;
}

/*
 ** Search for a function
 */
struct label *function_search(char *name)
{
    struct label *explore;
    
    explore = function_hash[label_hash_value(name)];
    while (explore != NULL) {
        if (strcmp(explore->name, name) == 0)
            return explore;
        explore = explore->next;
    }
    return NULL;
}

/*
 ** Add a constant
 */
struct label *function_add(char *name)
{
    struct label **previous;
    struct label *new_one;
    
    new_one = malloc(sizeof(struct label) + strlen(name));
    if (new_one == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }
    new_one->used = 0;
    new_one->length = 0;
    strcpy(new_one->name, name);
    previous = &function_hash[label_hash_value(name)];
    new_one->next = *previous;
    *previous = new_one;
    return new_one;
}

/*
 ** Search for a name with defined signedness
 */
struct signedness *signed_search(char *name)
{
    struct signedness *explore;
    
    explore = signed_hash[label_hash_value(name)];
    while (explore != NULL) {
        if (strcmp(explore->name, name) == 0)
            return explore;
        explore = explore->next;
    }
    return NULL;
}

/*
 ** Add a name with defined signedness
 */
struct signedness *signed_add(char *name)
{
    struct signedness **previous;
    struct signedness *new_one;
    
    new_one = malloc(sizeof(struct signedness) + strlen(name));
    if (new_one == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }
    new_one->sign = 0;
    strcpy(new_one->name, name);
    previous = &signed_hash[label_hash_value(name)];
    new_one->next = *previous;
    *previous = new_one;
    return new_one;
}

/*
 ** Search for a constant
 */
struct constant *constant_search(char *name)
{
    struct constant *explore;
    
    explore = constant_hash[label_hash_value(name)];
    while (explore != NULL) {
        if (strcmp(explore->name, name) == 0)
            return explore;
        explore = explore->next;
    }
    return NULL;
}

/*
 ** Add a constant
 */
struct constant *constant_add(char *name)
{
    struct constant **previous;
    struct constant *new_one;
    
    new_one = malloc(sizeof(struct constant) + strlen(name));
    if (new_one == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }
    new_one->value = 0;
    strcpy(new_one->name, name);
    previous = &constant_hash[label_hash_value(new_one->name)];
    new_one->next = *previous;
    *previous = new_one;
    return new_one;
}

/*
 ** Search for a label
 */
struct label *label_search(char *name)
{
    struct label *explore;
    
    explore = label_hash[label_hash_value(name)];
    while (explore != NULL) {
        if (strcmp(explore->name, name) == 0)
            return explore;
        explore = explore->next;
    }
    return NULL;
}

/*
 ** Add a label
 */
struct label *label_add(char *name)
{
    struct label **previous;
    struct label *new_one;
    
    new_one = malloc(sizeof(struct label) + strlen(name));
    if (new_one == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }
    new_one->used = 0;
    strcpy(new_one->name, name);
    previous = &label_hash[label_hash_value(name)];
    new_one->length = 0;
    new_one->next = *previous;
    *previous = new_one;
    return new_one;
}

/*
 ** Search for an array
 */
struct label *array_search(char *name)
{
    struct label *explore;
    
    explore = array_hash[label_hash_value(name)];
    while (explore != NULL) {
        if (strcmp(explore->name, name) == 0)
            return explore;
        explore = explore->next;
    }
    return NULL;
}

/*
 ** Add an array
 */
struct label *array_add(char *name)
{
    struct label **previous;
    struct label *new_one;
    
    new_one = malloc(sizeof(struct label) + strlen(name));
    if (new_one == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }
    new_one->used = 0;
    strcpy(new_one->name, name);
    previous = &array_hash[label_hash_value(name)];
    new_one->next = *previous;
    *previous = new_one;
    return new_one;
}

/*
 ** Search for a macro
 */
struct macro *macro_search(char *name)
{
    struct macro *explore;
    
    explore = macro_hash[label_hash_value(name)];
    while (explore != NULL) {
        if (strcmp(explore->name, name) == 0)
            return explore;
        explore = explore->next;
    }
    return NULL;
}

/*
 ** Add a macro
 */
struct macro *macro_add(char *name)
{
    struct macro **previous;
    struct macro *new_one;
    
    new_one = malloc(sizeof(struct macro) + strlen(name));
    if (new_one == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }
    new_one->total_arguments = 0;
    new_one->in_use = 0;
    new_one->definition = NULL;
    new_one->length = 0;
    new_one->max_length = 0;
    strcpy(new_one->name, name);
    previous = &macro_hash[label_hash_value(name)];
    new_one->next = *previous;
    *previous = new_one;
    return new_one;
}

/*
 ** Avoid spaces
 */
int lex_skip_spaces(void) {
    int something = 0;
    
    if (line_pos == 0)
        something = 1;
    while (line_pos < line_size && isspace(line[line_pos])) {
        line_pos++;
        something = 1;
    }
    return something;
}

/*
 ** Sneak-peek to next character
 */
int lex_sneak_peek(void) {
    if (accumulated.length > 0) {
        if (accumulated.definition[accumulated.length - 1].lex == C_LPAREN)
            return '(';
        return 0;
    }
    lex_skip_spaces();
    if (line_pos == line_size)
        return '\0';
    return toupper(line[line_pos]);
}

/*
 ** Gets another lexical component
 ** Output:
 **  lex = lexical component
 **  name = identifier or string
 **  value = value
 */
void get_lex(void) {
    int spaces;
    char *p;

    if (accumulated.length > 0) {
        --accumulated.length;
        lex = accumulated.definition[accumulated.length].lex;
        value = accumulated.definition[accumulated.length].value;
        if (lex == C_STRING) {
            name_size = value;
            if (name_size)
                memcpy(name, accumulated.definition[accumulated.length].name, name_size);
        } else {
            strcpy(name, accumulated.definition[accumulated.length].name);
        }
        free(accumulated.definition[accumulated.length].name);
        return;
    }
    name[0] = '\0';
    spaces = lex_skip_spaces();
    if (line_pos == line_size) {
        lex = C_END;
        return;
    }
    if (isalpha(line[line_pos]) ||
        line[line_pos] == '#' ||
        (spaces && line[line_pos] == '.') ||
        (line_pos > 0 && line[line_pos - 1] == ',' && line[line_pos] == '.') ||
        (line_pos > 0 && line[line_pos - 1] == ':' && line[line_pos] == '.')) {  /* Name, label or local label */
        if (line[line_pos] == '.') {
            strcpy(name, global_label);
            p = name + strlen(name);
            value = 1;
        } else {
            name[0] = '\0';
            p = name;
            value = 0;
        }
        *p++ = toupper(line[line_pos]);
        line_pos++;
        while (line_pos < line_size
               && (isalnum(line[line_pos]) || line[line_pos] == '_' || line[line_pos] == '#')) {
            if (p - name < MAX_LINE_SIZE - 1)
                *p++ = toupper(line[line_pos]);
            line_pos++;
            if (p - name == 3 && name[0] == 'C' && name[1] == 'H' && name[2] == 'R' && line[line_pos] == '$' && line[line_pos + 1] != ':') {    /* Hack to support CHR$ */
                *p++ = line[line_pos];
                line_pos++;
            }
        }
        *p = '\0';
        name_size = (int) (p - name);
        if (line_pos < line_size && line[line_pos] == ':' && line_start
            && strcmp(name, "RETURN") != 0 && strcmp(name, "CLS") != 0 && strcmp(name, "WAIT") != 0
            && strcmp(name, "RESTORE") != 0 && strcmp(name, "WEND") != 0
            && strcmp(name, "DO") != 0 && strcmp(name, "NEXT") != 0) {
            lex = C_LABEL;
            line_pos++;
        } else {
            lex = C_NAME;
        }
        line_start = 0;
        return;
    }
    if (isdigit(line[line_pos])) {  /* Decimal number */
        value = 0;
        while (line_pos < line_size && isdigit(line[line_pos]))
            value = (value * 10) + line[line_pos++] - '0';
        if (line[line_pos] == '.') {
            line_pos++;
            strcpy(name, "1");
        }
        lex = C_NUM;
        line_start = 0;
        return;
    }
    if (line[line_pos] == '$' && line_pos + 1 < line_size
        && isxdigit(line[line_pos + 1])) {  /* Hexadecimal number */
        value = 0;
        line_pos++;
        while (line_pos < line_size && isxdigit(line[line_pos])) {
            int temp;
            
            temp = toupper(line[line_pos]) - '0';
            if (temp > 9)
                temp -= 7;
            value = (value << 4) | temp;
            line_pos++;
        }
        if (line[line_pos] == '.') {
            line_pos++;
            strcpy(name, "1");
        }
        lex = C_NUM;
        line_start = 0;
        return;
    }
    if (line[line_pos] == '&' && line_pos + 1 < line_size
        && (line[line_pos + 1] == '0' || line[line_pos + 1] == '1')) {  /* Binary number */
        value = 0;
        line_pos++;
        while (line_pos < line_size && (line[line_pos] == '0' || line[line_pos] == '1')) {
            value = (value << 1) | (line[line_pos] & 1);
            line_pos++;
        }
        if (line[line_pos] == '.') {
            line_pos++;
            strcpy(name, "1");
        }
        lex = C_NUM;
        line_start = 0;
        return;
    }
    if (line[line_pos] == '"') {  /* String */
        line_pos++;
        p = name;
        while (line_pos < line_size && line[line_pos] != '"') {
            int c;
            int digits;
            
            if (line[line_pos] == '\\') {
                line_pos++;
                if (line_pos < line_size && (line[line_pos] == '"' || line[line_pos] == '\\')) {
                    c = line[line_pos++];
                } else {
                    c = 0;
                    digits = 0;
                    while (line_pos < line_size && isdigit(line[line_pos])) {
                        c = c * 10 + (line[line_pos] - '0');
                        line_pos++;
                        if (++digits == 3)
                            break;
                    }
                    if (c < 0)
                        c = 0;
                    if (c > 255)
                        c = 255;
                }
            } else {
                c = line[line_pos++];
            }
            if (p - name < MAX_LINE_SIZE - 1)
                *p++ = c;
        }
        *p = '\0';
        name_size = (int) (p - name);
        if (line_pos < line_size && line[line_pos] == '"') {
            line_pos++;
        } else {
            emit_error("unfinished string");
        }
        lex = C_STRING;
        line_start = 0;
        return;
    }
    line_start = 0;
    switch (line[line_pos]) {
        case '=':
            line_pos++;
            lex = C_EQUAL;
            break;
        case '+':
            line_pos++;
            lex = C_PLUS;
            break;
        case '-':
            line_pos++;
            lex = C_MINUS;
            break;
        case '(':
            line_pos++;
            lex = C_LPAREN;
            break;
        case ')':
            line_pos++;
            lex = C_RPAREN;
            break;
        case '<':
            line_pos++;
            lex = C_LESS;
            if (line[line_pos] == '=') {
                line_pos++;
                lex = C_LESSEQUAL;
            } else if (line[line_pos] == '>') {
                line_pos++;
                lex = C_NOTEQUAL;
            }
            break;
        case '>':
            line_pos++;
            lex = C_GREATER;
            if (line[line_pos] == '=') {
                line_pos++;
                lex = C_GREATEREQUAL;
            }
            break;
        case '*':
            line_pos++;
            lex = C_MUL;
            break;
        case '/':
            line_pos++;
            lex = C_DIV;
            break;
        case '%':
            line_pos++;
            lex = C_MOD;
            break;
        case ':':
            line_pos++;
            lex = C_COLON;
            break;
        case '.':
            line_pos++;
            lex = C_PERIOD;
            break;
        case ',':
            line_pos++;
            lex = C_COMMA;
            break;
        case '\'':
            line_pos = line_size;
            lex = C_END;
            break;
        default:
            line_pos++;
            lex = C_ERR;
            break;
    }
}

/*
 ** Check if explicit declaration is needed
 */
void check_for_explicit(char *name) {
    if (!option_explicit)
        return;
    sprintf(temp, "variable '%s' not defined previously", name);
    emit_error(temp);
}

/*
 ** Extend types
 **
 ** The signed flag propagates.
 */
int extend_types(struct node **node1, int type1, struct node **node2, int type2)
{
    int final_type;
    
    final_type = TYPE_16;   /* Promote to 16-bit */
    if ((type1 & MAIN_TYPE) == TYPE_8) {
        if (type1 & TYPE_SIGNED) {
            *node1 = node_create(N_EXTEND8S, 0, *node1, NULL);
        } else {
            *node1 = node_create(N_EXTEND8, 0, *node1, NULL);
        }
    }
    if (type1 & TYPE_SIGNED)
        final_type |= TYPE_SIGNED;
    if ((type2 & MAIN_TYPE) == TYPE_8) {
        if (type2 & TYPE_SIGNED) {
            *node2 = node_create(N_EXTEND8S, 0, *node2, NULL);
        } else {
            *node2 = node_create(N_EXTEND8, 0, *node2, NULL);
        }
    }
    if (type2 & TYPE_SIGNED)
        final_type |= TYPE_SIGNED;
    return final_type;
}

/*
 ** Mix types
 **
 ** The signed flag propagates.
 */
int mix_types(struct node **node1, int type1, struct node **node2, int type2)
{
    int c;
    
    c = (type1 & TYPE_SIGNED) | (type2 & TYPE_SIGNED);
    if ((type1 & MAIN_TYPE) == TYPE_8 && (type2 & MAIN_TYPE) == TYPE_8)   /* Both are 8-bit */
        return TYPE_8 | c;
    if ((type1 & MAIN_TYPE) == TYPE_16 && (type2 & MAIN_TYPE) == TYPE_16)   /* Both are 16-bit */
        return TYPE_16 | c;
    return extend_types(node1, type1, node2, type2);
}

/*
 ** Evaluates an expression for later usage.
 ** Result in A or HL.
 ** Doesn't need to propagate signed flag because the expression result is used immediately.
 */
struct node *evaluate_save_expression(int cast, int to_type)
{
    struct node *tree;
    int type;
    
    optimized = 0;
    tree = evaluate_level_0(&type);
    if (cast != 0) {
        if (to_type == TYPE_8 && (type & MAIN_TYPE) == TYPE_16) {
            tree = node_create(N_REDUCE16, 0, tree, NULL);
            type = TYPE_8;
        } else if (to_type == TYPE_16 && (type & MAIN_TYPE) == TYPE_8) {
            tree = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
            type = TYPE_16;
        }
    }
    node_label(tree);
/*    node_visual(tree); */  /* Debugging */
    return tree;
}

int evaluate_expression(int cast, int to_type, int label)
{
    struct node *tree;
    int type;
    
    optimized = 0;
    tree = evaluate_level_0(&type);
    if (cast != 0) {
        if (to_type == TYPE_8 && (type & MAIN_TYPE) == TYPE_16) {
            tree = node_create(N_REDUCE16, 0, tree, NULL);
            type = TYPE_8;
        } else if (to_type == TYPE_16 && (type & MAIN_TYPE) == TYPE_8) {
            tree = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
            type = TYPE_16;
        }
    }
    if (label != 0) {   /* Decision with 8-bit AND */
        if (tree->type == N_AND16 && tree->right->type == N_NUM16
            && (tree->right->value & ~0xff) == 0 && tree->left->type == N_LOAD16) {
            tree->left->type = N_LOAD8;
            tree->right->type = N_NUM8;
            tree->type = N_AND8;
            type = TYPE_8;
        } else if (tree->type == N_EXTEND8 && tree->left->type == N_AND8) {
            struct node *temp;
            
            temp = tree;
            tree = temp->left;
            temp->left = NULL;
            node_delete(temp);
            type = TYPE_8;
        }
    }
    if (label != 0 && (tree->type == N_NUM8 || tree->type == N_NUM16)) {
        if (tree->value == 0) {
            sprintf(temp, INTERNAL_PREFIX "%d", label);
            generic_jump(temp);     /* Jump over */
        } else {
            /* No code generated :) */
        }
        node_delete(tree);
        return type;
    }
    
    if (cast == 2)
        return type;
    node_label(tree);
    /*    node_visual(tree); */ /* Debugging */
    node_generate(tree, label);
    node_delete(tree);
    if (label != 0 && !optimized) {
        if ((type & MAIN_TYPE) == TYPE_8) {
            generic_test_8();
        } else {
            generic_test_16();
        }
        sprintf(temp, INTERNAL_PREFIX "%d", label);
        generic_jump_zero(temp);
    }
    return type;
}

/*
 ** Check for macro replacement
 */
void check_for_macro(void) {
    if (lex == C_NAME && macro_search(name) != NULL)  /* Function (macro) */
        replace_macro();
}

/*
 ** Expression evaluation level 0 (OR)
 */
struct node *evaluate_level_0(int *type)
{
    struct node *left;
    struct node *right;
    int type2;
    
    check_for_macro();
    left = evaluate_level_1(type);
    while (1) {
        if (lex == C_NAME && strcmp(name, "OR") == 0) {
            get_lex();
            check_for_macro();
            right = evaluate_level_1(&type2);
            *type = mix_types(&left, *type, &right, type2);
            if ((*type & MAIN_TYPE) == TYPE_8)
                left = node_create(N_OR8, 0, left, right);
            else
                left = node_create(N_OR16, 0, left, right);
        } else {
            break;
        }
    }
    return left;
}

/*
 ** Expression evaluation level 1 (XOR)
 */
struct node *evaluate_level_1(int *type)
{
    struct node *left;
    struct node *right;
    int type2;
    
    check_for_macro();
    left = evaluate_level_2(type);
    while (1) {
        if (lex == C_NAME && strcmp(name, "XOR") == 0) {
            get_lex();
            check_for_macro();
            right = evaluate_level_2(&type2);
            *type = mix_types(&left, *type, &right, type2);
            if ((*type & MAIN_TYPE) == TYPE_8)
                left = node_create(N_XOR8, 0, left, right);
            else
                left = node_create(N_XOR16, 0, left, right);
        } else {
            break;
        }
    }
    return left;
}

/*
 ** Expression evaluation level 2 (AND)
 */
struct node *evaluate_level_2(int *type)
{
    struct node *left;
    struct node *right;
    int type2;
    
    check_for_macro();
    left = evaluate_level_3(type);
    while (1) {
        if (lex == C_NAME && strcmp(name, "AND") == 0) {
            get_lex();
            check_for_macro();
            right = evaluate_level_3(&type2);
            *type = mix_types(&left, *type, &right, type2);
            if ((*type & MAIN_TYPE) == TYPE_8)
                left = node_create(N_AND8, 0, left, right);
            else
                left = node_create(N_AND16, 0, left, right);
        } else {
            break;
        }
    }
    return left;
}

/*
 ** Expression evaluation level 3 (= <> < <= > >=)
 */
struct node *evaluate_level_3(int *type)
{
    struct node *left;
    struct node *right;
    int type2;
    enum node_type operation8;
    enum node_type operation16;
    enum node_type operation8s;
    enum node_type operation16s;

    check_for_macro();
    left = evaluate_level_4(type);
    while (1) {
        if (lex == C_EQUAL) {
            operation8 = N_EQUAL8;
            operation16 = N_EQUAL16;
            operation8s = N_EQUAL8;
            operation16s = N_EQUAL16;
        } else if (lex == C_NOTEQUAL) {
            operation8 = N_NOTEQUAL8;
            operation16 = N_NOTEQUAL16;
            operation8s = N_NOTEQUAL8;
            operation16s = N_NOTEQUAL16;
        } else if (lex == C_LESS) {
            operation8 = N_LESS8;
            operation16 = N_LESS16;
            operation8s = N_LESS8S;
            operation16s = N_LESS16S;
        } else if (lex == C_LESSEQUAL) {
            operation8 = N_LESSEQUAL8;
            operation16 = N_LESSEQUAL16;
            operation8s = N_LESSEQUAL8S;
            operation16s = N_LESSEQUAL16S;
        } else if (lex == C_GREATER) {
            operation8 = N_GREATER8;
            operation16 = N_GREATER16;
            operation8s = N_GREATER8S;
            operation16s = N_GREATER16S;
        } else if (lex == C_GREATEREQUAL) {
            operation8 = N_GREATEREQUAL8;
            operation16 = N_GREATEREQUAL16;
            operation8s = N_GREATEREQUAL8S;
            operation16s = N_GREATEREQUAL16S;
        } else {
            break;
        }
        get_lex();
        check_for_macro();
        right = evaluate_level_4(&type2);
        *type = mix_types(&left, *type, &right, type2);
        if ((*type & MAIN_TYPE) == TYPE_8)
            left = node_create(*type & TYPE_SIGNED ? operation8s : operation8, 0, left, right);
        else
            left = node_create(*type & TYPE_SIGNED ? operation16s : operation16, 0, left, right);
        *type = TYPE_8;
    }
    return left;
}

/*
 ** Expression evaluation level 4 (+ - )
 */
struct node *evaluate_level_4(int *type)
{
    struct node *left;
    struct node *right;
    int type2;
    enum node_type operation8;
    enum node_type operation16;

    check_for_macro();
    left = evaluate_level_5(type);
    while (1) {
        if (lex == C_PLUS) {
            operation8 = N_PLUS8;
            operation16 = N_PLUS16;
        } else if (lex == C_MINUS) {
            operation8 = N_MINUS8;
            operation16 = N_MINUS16;
        } else {
            break;
        }
        get_lex();
        check_for_macro();
        right = evaluate_level_5(&type2);
        *type = mix_types(&left, *type, &right, type2);
        if ((*type & MAIN_TYPE) == TYPE_8)
            left = node_create(operation8, 0, left, right);
        else
            left = node_create(operation16, 0, left, right);
    }
    return left;
}

/*
 ** Expression evaluation level 5 (* / %)
 */
struct node *evaluate_level_5(int *type)
{
    struct node *left;
    struct node *right;
    int type2;
    enum node_type operation16;
    enum node_type operation16s;

    check_for_macro();
    left = evaluate_level_6(type);
    while (1) {
        if (lex == C_MUL) {
            operation16 = N_MUL16;
            operation16s = N_MUL16;
        } else if (lex == C_DIV) {
            operation16 = N_DIV16;
            operation16s = N_DIV16S;
        } else if (lex == C_MOD) {
            operation16 = N_MOD16;
            operation16s = N_MOD16S;
        } else {
            break;
        }
        get_lex();
        check_for_macro();
        right = evaluate_level_6(&type2);
        *type = extend_types(&left, *type, &right, type2);
        if (*type & TYPE_SIGNED)
            left = node_create(operation16s, 0, left, right);
        else
            left = node_create(operation16, 0, left, right);
    }
    return left;
}

/*
 ** Expression evaluation level 6 (- NOT)
 */
struct node *evaluate_level_6(int *type)
{
    struct node *left;
    
    if (lex == C_MINUS) {
        get_lex();
        check_for_macro();
        left = evaluate_level_6(type);
        if ((*type & MAIN_TYPE) == TYPE_8)
            left = node_create(N_NEG8, 0, left, NULL);
        else
            left = node_create(N_NEG16, 0, left, NULL);
    } else if (lex == C_NAME && strcmp(name, "NOT") == 0) {
        get_lex();
        check_for_macro();
        left = evaluate_level_6(type);
        if ((*type & MAIN_TYPE) == TYPE_8)
            left = node_create(N_NOT8, 0, left, NULL);
        else
            left = node_create(N_NOT16, 0, left, NULL);
    } else {
        check_for_macro();
        left = evaluate_level_7(type);
    }
    return left;
}

/*
 ** Expression evaluation level 7 (parenthesis, variables, and values)
 */
struct node *evaluate_level_7(int *type)
{
    struct node *tree;
    struct label *label;
    struct constant *constant;
    struct signedness *sign;
    
    if (lex == C_LPAREN) {
        get_lex();
        tree = evaluate_level_0(type);
        if (lex != C_RPAREN)
            emit_error("missing right parenthesis");
        else
            get_lex();
        return tree;
    }
    if (lex == C_STRING) {
        int temp;
        
        if (name_size == 0) {
            emit_error("empty string");
            temp = 0;
        } else {
            temp = name[0] & 0xff;
        }
        get_lex();
        *type = TYPE_8;
        return node_create(N_NUM8, temp, NULL, NULL);
    }
    if (lex == C_NAME) {
        if (strcmp(name, "INP") == 0) {
            get_lex();
            if (lex != C_LPAREN) {
                emit_error("missing left parenthesis in INP");
            }
            get_lex();
            tree = evaluate_level_0(type);
            if ((*type & MAIN_TYPE) == TYPE_8)
                tree = node_create((*type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
            tree = node_create(N_INP, 0, tree, NULL);
            if (lex != C_RPAREN) {
                emit_error("missing right parenthesis in INP");
            }
            get_lex();
            *type = TYPE_8;
            if (machine == CREATIVISION || machine == TI994A || machine == NES)
                emit_warning("Ignoring INP (not supported in this platform)");
            return tree;
        }
        if (strcmp(name, "PEEK") == 0) {
            get_lex();
            if (lex != C_LPAREN) {
                emit_error("missing left parenthesis in PEEK");
            }
            get_lex();
            tree = evaluate_level_0(type);
            if ((*type & MAIN_TYPE) == TYPE_8)
                tree = node_create((*type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
            tree = node_create(N_PEEK8, 0, tree, NULL);
            if (lex != C_RPAREN) {
                emit_error("missing right parenthesis in PEEK");
            }
            get_lex();
            *type = TYPE_8;
            return tree;
        }
        if (strcmp(name, "VPEEK") == 0) {
            if (machine == NES)
                emit_error("VPEEK cannot be used in NES/Famicom");
            get_lex();
            if (lex != C_LPAREN) {
                emit_error("missing left parenthesis in VPEEK");
            }
            get_lex();
            tree = evaluate_level_0(type);
            if ((*type & MAIN_TYPE) == TYPE_8)
                tree = node_create((*type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
            tree = node_create(N_VPEEK, 0, tree, NULL);
            if (lex != C_RPAREN) {
                emit_error("missing right parenthesis in VPEEK");
            }
            get_lex();
            *type = TYPE_8;
            return tree;
        }
        if (strcmp(name, "ABS") == 0) {
            get_lex();
            if (lex != C_LPAREN)
                emit_error("missing left parenthesis in ABS");
            get_lex();
            tree = evaluate_level_0(type);
            if ((*type & MAIN_TYPE) == TYPE_8)
                tree = node_create((*type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
            tree = node_create(N_ABS16, 0, tree, NULL);
            if (lex != C_RPAREN) {
                emit_error("missing right parenthesis in ABS");
            }
            get_lex();
            *type = TYPE_16;    /* It is unsigned now */
            return tree;
        }
        if (strcmp(name, "SGN") == 0) {
            get_lex();
            if (lex != C_LPAREN)
                emit_error("missing left parenthesis in SGN");
            get_lex();
            tree = evaluate_level_0(type);
            if ((*type & MAIN_TYPE) == TYPE_8)
                tree = node_create((*type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
            tree = node_create(N_SGN16, 0, tree, NULL);
            if (lex != C_RPAREN) {
                emit_error("missing right parenthesis in SGN");
            }
            get_lex();
            *type = TYPE_16 | TYPE_SIGNED;
            return tree;
        }
        if (strcmp(name, "CONT") == 0 || strcmp(name, "CONT1") == 0 || strcmp(name, "CONT2") == 0) {
            struct node *tree = NULL;
            int cont;
            
            *type = TYPE_8;
            if (strcmp(name, "CONT1") == 0)
                cont = 1;
            else if (strcmp(name, "CONT2") == 0)
                cont = 2;
            else
                cont = 0;
            get_lex();
            if (lex == C_PERIOD) {
                get_lex();
                if (strcmp(name, "SPINNER") == 0) {
                    if (machine != COLECOVISION && machine != COLECOVISION_SGM) {
                        emit_error("SPINNER is only available for Colecovision");
                        tree = node_create(N_NUM8, 0, NULL, NULL);
                    } else if (cont == 1) {
                        tree = node_create(N_SPINNER1, 0, NULL, NULL);
                    } else if (cont == 2) {
                        tree = node_create(N_SPINNER2, 0, NULL, NULL);
                    } else {
                        emit_error("Using CONT.SPINNER instead of CONT1 or CONT2");
                        tree = node_create(N_NUM8, 0, NULL, NULL);
                    }
                    tree = node_create(N_EXTEND8S, 0, tree, NULL);
                    *type = TYPE_16;
                    spinner_used = 1;
                } else if (strcmp(name, "KEY") == 0) {
                    if (cont == 1) {
                        tree = node_create(N_KEY1, 0, NULL, NULL);
                    } else if (cont == 2) {
                        tree = node_create(N_KEY2, 0, NULL, NULL);
                    } else {
                        tree = node_create(N_KEY1, 0, NULL, NULL);
                        tree = node_create(N_AND8, 0, tree, node_create(N_KEY2, 0, NULL, NULL));
                    }
                } else {
                    if (cont == 1) {
                        tree = node_create(N_JOY1, 0, NULL, NULL);
                    } else if (cont == 2) {
                        tree = node_create(N_JOY2, 0, NULL, NULL);
                    } else {
                        tree = node_create(N_JOY1, 0, NULL, NULL);
                        tree = node_create(N_OR8, 0, tree, node_create(N_JOY2, 0, NULL, NULL));
                    }
                }
                if (lex != C_NAME) {
                    emit_error("CONT syntax error");
                } else if (strcmp(name, "UP") == 0) {
                    get_lex();
                    tree = node_create(N_AND8, 0, tree, node_create(N_NUM8, 1, NULL, NULL));
                } else if (strcmp(name, "RIGHT") == 0) {
                    get_lex();
                    tree = node_create(N_AND8, 0, tree, node_create(N_NUM8, 2, NULL, NULL));
                } else if (strcmp(name, "DOWN") == 0) {
                    get_lex();
                    tree = node_create(N_AND8, 0, tree, node_create(N_NUM8, 4, NULL, NULL));
                } else if (strcmp(name, "LEFT") == 0) {
                    get_lex();
                    tree = node_create(N_AND8, 0, tree, node_create(N_NUM8, 8, NULL, NULL));
                } else if (strcmp(name, "BUTTON") == 0) {
                    get_lex();
                    tree = node_create(N_AND8, 0, tree, node_create(N_NUM8, 0x40, NULL, NULL));
                } else if (strcmp(name, "BUTTON2") == 0) {
                    get_lex();
                    tree = node_create(N_AND8, 0, tree, node_create(N_NUM8, 0x80, NULL, NULL));
                } else if (strcmp(name, "KEY") == 0 || strcmp(name, "SPINNER") == 0) {
                    get_lex();
                } else {
                    emit_error("Wrong field for CONT");
                }
            } else {
                if (cont == 1) {
                    tree = node_create(N_JOY1, 0, NULL, NULL);
                } else if (cont == 2) {
                    tree = node_create(N_JOY2, 0, NULL, NULL);
                } else {
                    tree = node_create(N_JOY1, 0, NULL, NULL);
                    tree = node_create(N_OR8, 0, tree, node_create(N_JOY2, 0, NULL, NULL));
                }
            }
            return tree;
        }
        if (strcmp(name, "RANDOM") == 0) {
            get_lex();
            if (lex == C_LPAREN) {
                get_lex();
                tree = evaluate_level_0(type);
                if ((*type & MAIN_TYPE) == TYPE_8)
                    tree = node_create(N_EXTEND8, 0, tree, NULL);
                tree = node_create(N_MOD16, 0, node_create(N_RANDOM, 0, NULL, NULL), tree);
                if (lex != C_RPAREN) {
                    emit_error("missing right parenthesis in RANDOM");
                }
                get_lex();
            } else {
                tree = node_create(N_RANDOM, 0, NULL, NULL);
            }
            *type = TYPE_16;
            return tree;
        }
        if (strcmp(name, "FRAME") == 0) {
            get_lex();
            tree = node_create(N_FRAME, 0, NULL, NULL);
            *type = TYPE_16;
            return tree;
        }
        if (strcmp(name, "MUSIC") == 0) {
            int c;
            
            get_lex();
            if (lex != C_PERIOD) {
                emit_error("missing period in MUSIC");
            } else {
                get_lex();
            }
            if (lex != C_NAME) {
                emit_error("syntax error in MUSIC");
                c = 0;
            } else if (strcmp(name, "PLAYING") == 0) {
                get_lex();
                c = 0;
            } else if (strcmp(name, "FM_AVAILABLE") == 0 && (machine == MSX || machine == MSX2 || machine == SMS)) {
                get_lex();
                c = 1;
            } else if (strcmp(name, "FM_ENABLED") == 0 && (machine == MSX || machine == MSX2 || machine == SMS)) {
                get_lex();
                c = 2;
            } else {
                emit_error("unhandled variable in MUSIC");
                get_lex();
            }
            tree = node_create(N_MUSIC, c, NULL, NULL);
            *type = TYPE_8;
            return tree;
        }
        if (strcmp(name, "VDP") == 0) {
            get_lex();
            if (lex != C_PERIOD) {
                emit_error("missing period in VDP");
            } else {
                get_lex();
            }
            if (lex != C_NAME || strcmp(name, "STATUS") != 0) {
                emit_error("only allowed VDP.STATUS");
            } else {
                get_lex();
            }
            tree = node_create(N_VDPSTATUS, 0, NULL, NULL);
            *type = TYPE_8;
            return tree;
        }
        if (strcmp(name, "NTSC") == 0) {
            get_lex();
            tree = node_create(N_NTSC, 0, NULL, NULL);
            *type = TYPE_8;
            return tree;
        }
        if (strcmp(name, "USR") == 0) {  /* Call to function written in assembler */
            get_lex();
            tree = process_usr(0);
            *type = TYPE_16;
            return tree;
        }
        if (strcmp(name, "VARPTR") == 0) {  /* Access to variable/array/label address */
            *type = TYPE_16;
            get_lex();
            check_for_macro();
            if (lex != C_NAME) {
                emit_error("missing variable name for VARPTR");
                return node_create(N_NUM16, 0, NULL, NULL);
            }
            if (lex_sneak_peek() == '(') {  /* Indexed access */
                int type2;
                struct node *addr;

                label = array_search(name);
                if (label != NULL) {    /* Found array */
                } else {
                    label = label_search(name);
                    if (label != NULL) {
                        if (label->used & LABEL_IS_VARIABLE) {
                            emit_error("using array but not defined");
                        }
                    } else {
                        label = label_add(name);
                    }
                }
                get_lex();
                if (lex != C_LPAREN)
                    emit_error("missing left parenthesis in array access");
                else
                    get_lex();
                tree = evaluate_level_0(&type2);
                if (lex != C_RPAREN)
                    emit_error("missing right parenthesis in array access");
                else
                    get_lex();
                addr = node_create(N_ADDR, 0, NULL, NULL);
                addr->label = label;
                if ((type2 & MAIN_TYPE) == TYPE_8)
                    tree = node_create(N_EXTEND8, 0, tree, NULL);
                if (label->name[0] == '#') {
                    tree = node_create(N_MUL16, 0, tree,
                                       node_create(N_NUM16, 2, NULL, NULL));
                }
                return node_create(N_PLUS16, 0, addr, tree);
            }
            constant = constant_search(name);
            if (constant != NULL) {
                emit_error("constants doesn't have address for VARPTR");
                get_lex();
                return node_create(N_NUM16, 0, NULL, NULL);
            }
            label = label_search(name);
            if (label != NULL && (label->used & LABEL_IS_VARIABLE) == 0) {
                char buffer[MAX_LINE_SIZE];
                
                sprintf(buffer, "variable name '%s' already defined with other purpose", name);
                emit_error(buffer);
                label = NULL;
            }
            if (label == NULL) {
                check_for_explicit(name);
                label = label_add(name);
                if (name[0] == '#')
                    label->used = TYPE_16;
                else
                    label->used = TYPE_8;
                label->used |= LABEL_IS_VARIABLE;
            }
            get_lex();
            tree = node_create(N_ADDR, 0, NULL, NULL);
            tree->label = label;
            return tree;
        }
        if (strcmp(name, "LEN") == 0) { /* Access to string length */
            int c;
            
            get_lex();
            if (lex != C_LPAREN)
                emit_error("missing left parenthesis in LEN");
            else
                get_lex();
            if (lex != C_STRING) {
                c = 0;
                emit_error("missing string inside LEN");
            } else {
                c = name_size;
                get_lex();
            }
            if (lex != C_RPAREN)
                emit_error("missing right parenthesis in LEN");
            else
                get_lex();
            *type = TYPE_16;
            return node_create(N_NUM16, c, NULL, NULL);
        }
        if (strcmp(name, "POS") == 0) { /* Access to current screen position */
            int type2;
            
            get_lex();
            if (lex != C_LPAREN)
                emit_error("missing left parenthesis in POS");
            else
                get_lex();
            tree = evaluate_level_0(&type2);
            node_delete(tree);
            if (lex != C_RPAREN)
                emit_error("missing right parenthesis in POS");
            else
                get_lex();
            *type = TYPE_16;
            tree = node_create(N_POS, 0, NULL, NULL);
            tree = node_create(N_MINUS16, 0, tree, node_create(N_NUM16, (machine == SMS) ? 0x3800 : 0x1800, NULL, NULL));
            if (machine == SMS)
                tree = node_create(N_DIV16, 0, tree, node_create(N_NUM16, 2, NULL, NULL));
            return tree;
        }
        if (lex_sneak_peek() == '(') {  /* Indexed access */
            int type2;
            struct node *addr;
            struct signedness *sign;
            
            if (name[0] == '#')
                *type = TYPE_16;
            else
                *type = TYPE_8;
            sign = signed_search(name);
            if (sign != NULL && sign->sign == 1)
                *type |= TYPE_SIGNED;
            label = array_search(name);
            if (label != NULL) {    /* Found array */
            } else {
                label = label_search(name);
                if (label != NULL) {
                    if (label->used & LABEL_IS_VARIABLE) {
                        emit_error("using array but not defined");
                    }
                } else {
                    label = label_add(name);
                }
            }
            get_lex();
            if (lex != C_LPAREN)
                emit_error("missing left parenthesis in array access");
            else
                get_lex();
            tree = evaluate_level_0(&type2);
            if (lex != C_RPAREN)
                emit_error("missing right parenthesis in array access");
            else
                get_lex();
            addr = node_create(N_ADDR, 0, NULL, NULL);
            addr->label = label;
            if ((type2 & MAIN_TYPE) == TYPE_8) {
                tree = node_create(N_EXTEND8, 0, tree, NULL);
            }
            if ((*type & MAIN_TYPE) == TYPE_16) {
                tree = node_create(N_MUL16, 0, tree,
                                   node_create(N_NUM16, 2, NULL, NULL));
            }
            tree = node_create((*type & MAIN_TYPE) == TYPE_16 ? N_PEEK16 : N_PEEK8, 0,
                               node_create(N_PLUS16, 0, addr, tree), NULL);
            return tree;
        }
        constant = constant_search(name);
        if (constant != NULL) {
            get_lex();
            if (constant->name[0] == '#') {
                *type = TYPE_16;
                return node_create(N_NUM16, constant->value & 0xffff, NULL, NULL);
            }
            *type = TYPE_8;
            return node_create(N_NUM8, constant->value & 0xff, NULL, NULL);
        }
        sign = signed_search(name);
        if (sign != NULL && sign->sign == 1)
            *type = TYPE_SIGNED;
        else
            *type = 0;
        label = label_search(name);
        if (label != NULL && (label->used & LABEL_IS_VARIABLE) == 0) {
            char buffer[MAX_LINE_SIZE];
            
            sprintf(buffer, "variable name '%s' already defined with other purpose", name);
            emit_error(buffer);
            label = NULL;
        }
        if (label == NULL) {
            check_for_explicit(name);
            label = label_add(name);
            if (name[0] == '#')
                label->used = TYPE_16;
            else
                label->used = TYPE_8;
            label->used |= LABEL_IS_VARIABLE;
        }
        label->used |= LABEL_VAR_READ;
        *type |= label->used & MAIN_TYPE;
        get_lex();
        if ((*type & MAIN_TYPE) == TYPE_8)
            tree = node_create(N_LOAD8, 0, NULL, NULL);
        else
            tree = node_create(N_LOAD16, 0, NULL, NULL);
        tree->label = label;
        return tree;
    }
    if (lex == C_NUM) {
        int temp;
        
        temp = value;
        if (name[0] == '1') {
            get_lex();
            *type = TYPE_8;
            return node_create(N_NUM8, temp & 0xff, NULL, NULL);
        }
        get_lex();
        *type = TYPE_16;
        return node_create(N_NUM16, temp & 0xffff, NULL, NULL);
    }
    emit_error("bad syntax for expression");
    *type = TYPE_16;
    return node_create(N_NUM16, 0, NULL, NULL);
}

/*
** Process call to assembly language
*/
struct node *process_usr(int is_call)
{
    struct node *tree;
    struct node *list;
    struct node *last_list;
    int c;
    struct label *function;
    int type2;
    
    if (lex != C_NAME) {
        if (is_call)
            emit_error("missing function name in CALL");
        else
            emit_error("missing function name in USR");
    }
    function = function_search(name);
    if (function == NULL)
        function = function_add(name);
    get_lex();
    tree = NULL;
    list = NULL;
    last_list = NULL;
    c = 0;
    if (lex == C_LPAREN) {
        get_lex();
        while (1) {
            tree = evaluate_level_0(&type2);
            if ((type2 & MAIN_TYPE) == TYPE_8)
                tree = node_create((type2 & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
            tree = node_create(N_COMMA, 0, tree, NULL);
            if (list == NULL) {
                list = tree;
            } else {
                last_list->right = tree;
            }
            last_list = tree;
            c++;
            if (lex != C_COMMA)
                break;
            get_lex();
        }
        if (lex == C_RPAREN)
            get_lex();
        else
            emit_error("missing right parenthesis");
    }
    if (c > 1 && target != CPU_Z80)
        emit_error("more than one argument for USR (non-Z80 target)");
    else if (c > 5 && target == CPU_Z80)
        emit_error("more than five arguments for USR (Z80 target)");
    tree = node_create(N_USR, c, list, NULL);
    tree->label = function;
    return tree;
}

/*
 ** Push into the lexical analyzer buffer
 */
void accumulated_push(enum lexical_component lex, int value, char *name)
{
    if (accumulated.length >= accumulated.max_length) {
        accumulated.definition = realloc(accumulated.definition, (accumulated.max_length + 1) * 2 * sizeof(struct macro_def));
        if (accumulated.definition == NULL) {
            emit_error("out of memory in accumulated_push");
            exit(EXIT_FAILURE);
        }
        accumulated.max_length = (accumulated.max_length + 1) * 2;
    }
    accumulated.definition[accumulated.length].lex = lex;
    accumulated.definition[accumulated.length].value = value;
    if (lex == C_STRING)
        accumulated.definition[accumulated.length].name = malloc(value + 1);
    else
        accumulated.definition[accumulated.length].name = malloc(strlen(name) + 1);
    if (accumulated.definition[accumulated.length].name == NULL) {
        emit_error("out of memory in accumulated_push");
        exit(EXIT_FAILURE);
    }
    if (lex == C_STRING) {
        if (value > 0)
            memcpy(accumulated.definition[accumulated.length].name, name, value);
    } else {
        strcpy(accumulated.definition[accumulated.length].name, name);
    }
    accumulated.length++;
}

/*
** Replace a macro
*/
int replace_macro(void)
{
    struct macro *macro;
    char function[MAX_LINE_SIZE];
    int total_arguments;
    int c;
    int d;
    int level;
    struct macro_arg *argument;
    
    strcpy(function, name);
    macro = macro_search(function);
    get_lex();
    if (macro->in_use) {
        emit_error("Recursion in FN name");
        return 1;
    }
    macro->in_use = 1;
    total_arguments = macro->total_arguments;
    if (total_arguments > 0) {
        argument = calloc(total_arguments, sizeof(struct macro_arg));
        if (argument == NULL) {
            emit_error("out of memory in call to FN");
            return 1;
        }
        if (lex != C_LPAREN) {
            emit_error("missing left parenthesis in call to FN");
            return 1;
        }
        get_lex();
        c = 0;
        level = 0;
        while (c < total_arguments) {
            while (1) {
                if (level == 0 && (lex == C_RPAREN || lex == C_COMMA))
                    break;
                if (lex == C_END)   /* Avoid possibility of being stuck */
                    break;
                if (lex == C_LPAREN)
                    level++;
                if (lex == C_RPAREN)
                    level--;
                if (argument[c].length >= argument[c].max_length) {
                    argument[c].definition = realloc(argument[c].definition, (argument[c].max_length + 1) * 2 * sizeof(struct macro_def));
                    if (argument[c].definition == NULL) {
                        emit_error("out of memory in call to FN");
                        return 1;
                    }
                    argument[c].max_length = (argument[c].max_length + 1) * 2;
                }
                argument[c].definition[argument[c].length].lex = lex;
                if (lex == C_STRING)
                    value = name_size;
                argument[c].definition[argument[c].length].value = value;
                if (lex == C_STRING)
                    argument[c].definition[argument[c].length].name = malloc(name_size + 1);
                else
                    argument[c].definition[argument[c].length].name = malloc(strlen(name) + 1);
                if (argument[c].definition[argument[c].length].name == NULL) {
                    emit_error("out of memory in call to FN");
                    return 1;
                }
                if (lex == C_STRING) {
                    if (name_size)
                        memcpy(argument[c].definition[argument[c].length].name, name, name_size);
                } else {
                    strcpy(argument[c].definition[argument[c].length].name, name);
                }
                argument[c].length++;
                get_lex();
            }
            if (lex == C_COMMA && c + 1 < total_arguments) {
                get_lex();
                c++;
                continue;
            }
            if (lex == C_RPAREN && c + 1 == total_arguments) {
                get_lex();
                break;
            }
            emit_error("syntax error in call to FN");
            break;
        }
    } else {
        argument = NULL;
    }
    accumulated_push(lex, value, name); /* The actual one for later */
    
    /*
     ** Push macro into lexical analyzer
     */
    for (c = macro->length - 1; c >= 0; c--) {
        if (macro->definition[c].lex == C_ERR) {
            struct macro_arg *arg;
            
            arg = &argument[macro->definition[c].value];
            for (d = arg->length - 1; d >= 0; d--) {
                accumulated_push(arg->definition[d].lex, arg->definition[d].value, arg->definition[d].name);
            }
        } else {
            accumulated_push(macro->definition[c].lex, macro->definition[c].value, macro->definition[c].name);
        }
    }
    for (c = 0; c < total_arguments; c++)
        free(argument[c].definition);
    c = --accumulated.length;
    lex = accumulated.definition[c].lex;
    value = accumulated.definition[c].value;
    strcpy(name, accumulated.definition[c].name);
    free(accumulated.definition[c].name);
    macro->in_use = 0;
    return 0;
}

/*
 ** Compile an assignment
 */
void compile_assignment(int is_read)
{
    struct node *tree;
    struct node *var;
    int type;
    int type2;
    struct label *label;
    struct signedness *sign;
    
    if (lex != C_NAME) {
        emit_error("name required for assignment");
        return;
    }
    if (lex_sneak_peek() == '(') {  /* Indexed access */
        int type2;
        struct node *addr;
        
        if (name[0] == '#')
            type2 = TYPE_16;
        else
            type2 = TYPE_8;
        sign = signed_search(name);
        if (sign != NULL && sign->sign == 1)
            type2 |= TYPE_SIGNED;
        label = array_search(name);
        if (label == NULL) {    /* Found array */
            emit_error("using array without previous DIM, autoassigning DIM(10)");
            label = array_add(name);
            label->length = 10;
        }
        get_lex();
        if (lex != C_LPAREN)
            emit_error("missing left parenthesis in array access");
        else
            get_lex();
        tree = evaluate_level_0(&type);
        if (lex != C_RPAREN)
            emit_error("missing right parenthesis in array access");
        else
            get_lex();
        addr = node_create(N_ADDR, 0, NULL, NULL);
        addr->label = label;
        if ((type & MAIN_TYPE) == TYPE_8)
            tree = node_create(N_EXTEND8, 0, tree, NULL);
        if ((type2 & MAIN_TYPE) == TYPE_16) {
            tree = node_create(N_MUL16, 0, tree,
                               node_create(N_NUM16, 2, NULL, NULL));
        }
        addr = node_create(N_PLUS16, 0, addr, tree);
        if (is_read) {
            tree = node_create(is_read == 1 ? N_READ16 : N_READ8, 0, NULL, NULL);
            type = is_read == 1 ? TYPE_16 : TYPE_8;
        } else {
            if (lex != C_EQUAL) {
                emit_error("required '=' for assignment");
                return;
            }
            get_lex();
            tree = evaluate_level_0(&type);
        }
        if ((type2 & MAIN_TYPE) == TYPE_16 && (type & MAIN_TYPE) == TYPE_8)
            tree = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
        else if ((type2 & MAIN_TYPE) == TYPE_8 && (type & MAIN_TYPE) == TYPE_16)
            tree = node_create(N_REDUCE16, 0, tree, NULL);
        if ((type2 & MAIN_TYPE) == TYPE_16)
            tree = node_create(N_ASSIGN16, 0, tree, addr);
        else if ((type2 & MAIN_TYPE) == TYPE_8)
            tree = node_create(N_ASSIGN8, 0, tree, addr);
        tree->label = label;
        node_label(tree);
/*        node_visual(tree); */ /* @@@ debugging */
        node_generate(tree, 0);
        node_delete(tree);
        return;
    }
    strcpy(assigned, name);
    sign = signed_search(name);
    if (sign != NULL && sign->sign == 1)
        type2 = TYPE_SIGNED;
    else
        type2 = 0;
    label = label_search(name);
    if (label != NULL && (label->used & LABEL_IS_VARIABLE) == 0) {
        char buffer[MAX_LINE_SIZE];
        
        sprintf(buffer, "variable name '%s' already defined with other purpose", name);
        emit_error(buffer);
        label = NULL;
    }
    if (label == NULL) {
        check_for_explicit(name);
        label = label_add(name);
        if (name[0] == '#')
            label->used = TYPE_16;
        else
            label->used = TYPE_8;
        label->used |= LABEL_IS_VARIABLE;
    }
    label->used |= LABEL_VAR_WRITE;
    type2 |= label->used & MAIN_TYPE;
    get_lex();
    if (is_read) {
        tree = node_create(is_read == 1 ? N_READ16 : N_READ8, 0, NULL, NULL);
        type = is_read == 1 ? TYPE_16 : TYPE_8;
    } else {
        if (lex != C_EQUAL) {
            emit_error("required '=' for assignment");
            return;
        }
        get_lex();
        tree = evaluate_level_0(&type);
    }
    if ((type2 & MAIN_TYPE) == TYPE_16 && (type & MAIN_TYPE) == TYPE_8)
        tree = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
    else if ((type2 & MAIN_TYPE) == TYPE_8 && (type & MAIN_TYPE) == TYPE_16)
        tree = node_create(N_REDUCE16, 0, tree, NULL);
    var = node_create(N_ADDR, 0, NULL, NULL);
    var->label = label_search(label->name);
    tree = node_create((type2 & MAIN_TYPE) == TYPE_8 ? N_ASSIGN8 : N_ASSIGN16, 0, tree, var);
    node_label(tree);
    node_generate(tree, 0);
    node_delete(tree);
}

/*
 ** Compile a statement
 */
void compile_statement(int check_for_else)
{
    struct label *label;
    int type;
    
    while (1) {
        if (lex == C_NAME) {
            last_is_return = 0;
          
            /*
             ** CVBasic core language
             */
            if (strcmp(name, "GOTO") == 0) {
                get_lex();
                if (lex != C_NAME) {
                    emit_error("bad syntax for GOTO");
                } else {
                    label = label_search(name);
                    if (label == NULL) {
                        label = label_add(name);
                    }
                    label->used |= LABEL_USED;
                    label->used |= LABEL_CALLED_BY_GOTO;
                    strcpy(temp, LABEL_PREFIX);
                    strcat(temp, name);
                    generic_jump(temp);
                    get_lex();
                }
            } else if (strcmp(name, "GOSUB") == 0) {
                get_lex();
                if (lex != C_NAME) {
                    emit_error("bad syntax for GOSUB");
                } else {
                    label = label_search(name);
                    if (label == NULL) {
                        label = label_add(name);
                    }
                    label->used |= LABEL_USED;
                    label->used |= LABEL_CALLED_BY_GOSUB;
                    strcpy(temp, LABEL_PREFIX);
                    strcat(temp, name);
                    generic_call(temp);
                    get_lex();
                }
            } else if (strcmp(name, "RETURN") == 0) {
                get_lex();
                generic_return();
                last_is_return = 1;
            } else if (strcmp(name, "IF") == 0) {
                int type;
                int label;
                int there_is_else;
                int label2;
                struct loop *new_loop;
                int block;
                
                get_lex();
                label = next_local++;
                type = evaluate_expression(0, 0, label);
                if (lex == C_NAME && strcmp(name, "GOTO") == 0) {
                    compile_statement(FALSE);
                    block = 0;
                } else if (lex != C_NAME || strcmp(name, "THEN") != 0) {
                    emit_error("missing THEN in IF");
                    block = 0;
                } else {
                    get_lex();
                    if (lex == C_END) {
                        block = 1;
                        new_loop = malloc(sizeof(struct loop));
                        if (new_loop == NULL) {
                            fprintf(stderr, "out of memory\n");
                            exit(EXIT_FAILURE);
                        }
                        new_loop->type = NESTED_IF;
                        new_loop->step = NULL;
                        new_loop->final = NULL;
                        new_loop->var[0] = 0;
                        new_loop->label_loop = label;
                        new_loop->label_exit = 0;
                        new_loop->next = loops;
                        loops = new_loop;
                    } else {
                        compile_statement(TRUE);
                        block = 0;
                    }
                }
                if (block) {
                    last_is_return = 0;
                    break;
                }
                if (lex == C_NAME && strcmp(name, "ELSE") == 0) {
                    there_is_else = 1;
                    get_lex();
                    label2 = next_local++;
                    sprintf(temp, INTERNAL_PREFIX "%d", label2);
                    generic_jump(temp);
                } else {
                    there_is_else = 0;
                    label2 = 0;
                }
                sprintf(temp, INTERNAL_PREFIX "%d", label);
                generic_label(temp);
                if (there_is_else) {
                    compile_statement(TRUE);
                    sprintf(temp, INTERNAL_PREFIX "%d", label2);
                    generic_label(temp);
                }
                last_is_return = 0;
            } else if (strcmp(name, "ELSEIF") == 0) {
                int type;
                
                get_lex();
                if (loops == NULL) {
                    emit_error("ELSEIF without IF");
                } else if (loops->type != NESTED_IF || loops->label_loop == 0) {
                    emit_error("bad nested ELSEIF");
                } else {
                    if (loops->var[0] != 1) {
                        loops->label_exit = next_local++;
                        loops->var[0] = 1;
                    }
                    sprintf(temp, INTERNAL_PREFIX "%d", loops->label_exit);
                    generic_jump(temp);
                    sprintf(temp, INTERNAL_PREFIX "%d", loops->label_loop);
                    generic_label(temp);
                    loops->label_loop = next_local++;
                    type = evaluate_expression(0, 0, loops->label_loop);
                    if (lex == C_NAME && strcmp(name, "GOTO") == 0) {
                        compile_statement(FALSE);
                    } else if (lex != C_NAME || strcmp(name, "THEN") != 0) {
                        emit_error("missing THEN in ELSEIF");
                    } else {
                        get_lex();
                    }
                }
                if (lex == C_END)
                    break;
                continue;
            } else if (strcmp(name, "ELSE") == 0) {
                if (check_for_else)
                    break;
                get_lex();
                if (loops == NULL) {
                    emit_error("ELSE without IF");
                } else if (loops->type != NESTED_IF) {
                    emit_error("bad nested ELSE");
                } else if (loops->label_loop == 0) {
                    emit_error("more than one ELSE");
                } else {
                    if (loops->var[0] != 1) {
                        loops->label_exit = next_local++;
                        loops->var[0] = 1;
                    }
                    sprintf(temp, INTERNAL_PREFIX "%d", loops->label_exit);
                    generic_jump(temp);
                    sprintf(temp, INTERNAL_PREFIX "%d", loops->label_loop);
                    generic_label(temp);
                    loops->label_loop = 0;
                }
                if (lex == C_END)
                    break;
                continue;
            } else if (strcmp(name, "END") == 0) {
                struct loop *popping;
                
                get_lex();
                if (lex == C_NAME && strcmp(name, "IF") == 0) {
                    get_lex();
                    if (loops == NULL || loops->type != NESTED_IF) {
                        emit_error("Bad nested END IF");
                    } else {
                        if (loops->var[0] == 1) {
                            sprintf(temp, INTERNAL_PREFIX "%d", loops->label_exit);
                            generic_label(temp);
                        }
                        if (loops->label_loop != 0) {
                            sprintf(temp, INTERNAL_PREFIX "%d", loops->label_loop);
                            generic_label(temp);
                        }
                        popping = loops;
                        loops = loops->next;
                        free(popping);
                    }
                } else if (lex == C_NAME && strcmp(name, "SELECT") == 0) {
                    get_lex();
                    if (loops == NULL || loops->type != NESTED_SELECT) {
                        emit_error("Bad nested END SELECT");
                    } else {
                        if (loops->label_loop != 0) {
                            sprintf(temp, INTERNAL_PREFIX "%d", loops->label_loop);
                            generic_label(temp);
                        }
                        sprintf(temp, INTERNAL_PREFIX "%d", loops->label_exit);
                        generic_label(temp);
                        popping = loops;
                        loops = loops->next;
                        free(popping);
                    }
                } else {
                    emit_error("wrong END");
                }
            } else if (strcmp(name, "FOR") == 0) {
                struct label *label;
                struct loop *new_loop;
                int label_loop;
                struct node *final = NULL;
                struct node *step = NULL;
                struct node *var;
                int positive;
                int type;
                int type_var;
                enum node_type comparison;
                struct signedness *sign;
                
                get_lex();
                compile_assignment(0);
                
                /* Avoid unnecessary warnings */
                label = label_search(assigned);
                if (label != NULL && (label->used & LABEL_IS_VARIABLE) != 0)
                    label->used |= LABEL_VAR_READ;
                
                new_loop = malloc(sizeof(struct loop) + strlen(assigned) + 1);
                if (new_loop == NULL) {
                    fprintf(stderr, "Out of memory\n");
                    exit(EXIT_FAILURE);
                }
                strcpy(new_loop->var, assigned);
                if (assigned[0] == '#')
                    type_var = TYPE_16;
                else
                    type_var = TYPE_8;
                sign = signed_search(assigned);
                if (sign != NULL && sign->sign == 1)
                    type_var |= TYPE_SIGNED;
                label_loop = next_local++;
                sprintf(temp, INTERNAL_PREFIX "%d", label_loop);
                generic_label(temp);
                if (lex != C_NAME || strcmp(name, "TO") != 0) {
                    emit_error("missing TO in FOR");
                } else {
                    get_lex();
                    final = evaluate_level_0(&type);
                    if ((type_var & MAIN_TYPE) == TYPE_16 && (type & MAIN_TYPE) == TYPE_8)
                        final = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, final, NULL);
                    else if ((type_var & MAIN_TYPE) == TYPE_8 && (type & MAIN_TYPE) == TYPE_16)
                        final = node_create(N_REDUCE16, 0, final, NULL);
                    positive = 2;
                    var = node_create((type_var & MAIN_TYPE) == TYPE_16 ? N_LOAD16 : N_LOAD8, 0, NULL, NULL);
                    var->label = label_search(new_loop->var);
                    if (lex == C_NAME && strcmp(name, "STEP") == 0) {
                        get_lex();
                        if (lex == C_MINUS) {
                            get_lex();
                            positive = 0;
                        }
                        step = evaluate_level_0(&type);
                        if ((type_var & MAIN_TYPE) == TYPE_16 && (type & MAIN_TYPE) == TYPE_8)
                            step = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, step, NULL);
                        else if ((type_var & MAIN_TYPE) == TYPE_8 && (type & MAIN_TYPE) == TYPE_16)
                            step = node_create(N_REDUCE16, 0, step, NULL);
                        if ((step->type == N_NUM8 && step->value == 1)
                         || (step->type == N_NUM16 && step->value == 1))
                            positive |= 1;
                    } else {
                        step = node_create((type_var & MAIN_TYPE) == TYPE_16 ? N_NUM16 : N_NUM8, 1, NULL, NULL);
                        positive |= 1;
                    }
                    if ((positive & 2) == 0) {  /* Negative step */
                        step = node_create((type_var & MAIN_TYPE) == TYPE_16 ? N_MINUS16 : N_MINUS8, 0, var, step);
                    } else {    /* Positive step */
                        step = node_create((type_var & MAIN_TYPE) == TYPE_16 ? N_PLUS16 : N_PLUS8, 0, var, step);
                    }
                    var = node_create(N_ADDR, 0, NULL, NULL);
                    var->label = label_search(new_loop->var);
                    step = node_create((type_var & MAIN_TYPE) == TYPE_16 ? N_ASSIGN16 : N_ASSIGN8, 0, step, var);
                    var = node_create((type_var & MAIN_TYPE) == TYPE_16 ? N_LOAD16 : N_LOAD8, 0, NULL, NULL);
                    var->label = label_search(new_loop->var);
                    if ((type_var & MAIN_TYPE) == TYPE_16) {
                        if (type_var & TYPE_SIGNED) {
                            if (final->type == N_NUM16 && final->value == 0x8000 && (positive & 1) != 0) {
                                final->value = 0x7fff;
                                comparison = N_EQUAL16;
                            } else {
                                comparison = (positive & 2) ? N_GREATER16S : N_LESS16S;
                            }
                        } else {
                            if (final->type == N_NUM16 && final->value == 0x0000 && (positive & 1) != 0) {
                                final->value = 0xffff;
                                comparison = N_EQUAL16;
                            } else {
                                comparison = (positive & 2) ? N_GREATER16 : N_LESS16;
                            }
                        }
                    } else {
                        if (type_var & TYPE_SIGNED) {
                            if (final->type == N_NUM8 && final->value == 0x80 && (positive & 1) != 0) {
                                final->value = 0x7f;
                                comparison = N_EQUAL8;
                            } else {
                                comparison = (positive & 2) ? N_GREATER8S : N_LESS8S;
                            }
                        } else {
                            if (final->type == N_NUM8 && final->value == 0x00 && (positive & 1) != 0) {
                                final->value = 0xff;
                                comparison = N_EQUAL8;
                            } else {
                                comparison = (positive & 2) ? N_GREATER8 : N_LESS8;
                            }
                        }
                    }
                    final = node_create(comparison, 0, var, final);
                }
                new_loop->type = NESTED_FOR;
                new_loop->step = step;
                new_loop->final = final;
                new_loop->label_loop = label_loop;
                new_loop->label_exit = 0;
                new_loop->next = loops;
                loops = new_loop;
            } else if (strcmp(name, "NEXT") == 0) {
                struct loop *popping;
                
                get_lex();
                if (loops == NULL) {
                    emit_error("NEXT without FOR");
                } else {
                    struct node *final = loops->final;
                    struct node *step = loops->step;
                    int label_loop = loops->label_loop;
                    int label_exit = loops->label_exit;
                    
                    if (loops->type != NESTED_FOR) {
                        emit_error("bad nested NEXT");
                        if (lex == C_NAME)
                            get_lex();
                    } else {
                        if (lex == C_NAME) {
                            if (strcmp(name, loops->var) != 0)
                                emit_error("bad nested NEXT");
                            get_lex();
                        }
                        node_label(step);
                        node_generate(step, 0);
                        if (final != NULL) {
                            optimized = 0;
                            node_label(final);
                            node_generate(final, label_loop);
                            if (!optimized) {
                                generic_test_8();
                                sprintf(temp, INTERNAL_PREFIX "%d", label_loop);
                                generic_jump_zero(temp);
                            }
                            node_delete(final);
                        }
                        node_delete(step);
                        if (label_exit != 0) {
                            sprintf(temp, INTERNAL_PREFIX "%d", label_exit);
                            generic_label(temp);
                        }
                        popping = loops;
                        loops = loops->next;
                        free(popping);
                    }
                }
            } else if (strcmp(name, "WHILE") == 0) {
                int label_loop;
                int label_exit;
                int type;
                struct loop *new_loop;
                
                get_lex();
                label_loop = next_local++;
                label_exit = next_local++;
                sprintf(temp, INTERNAL_PREFIX "%d", label_loop);
                generic_label(temp);
                type = evaluate_expression(0, 0, label_exit);
                new_loop = malloc(sizeof(struct loop));
                if (new_loop == NULL) {
                    fprintf(stderr, "Out of memory\n");
                    exit(EXIT_FAILURE);
                }
                new_loop->type = NESTED_WHILE;
                new_loop->step = NULL;
                new_loop->final = NULL;
                new_loop->var[0] = '\0';
                new_loop->label_loop = label_loop;
                new_loop->label_exit = label_exit;
                new_loop->next = loops;
                loops = new_loop;
            } else if (strcmp(name, "WEND") == 0) {
                struct loop *popping;
                
                get_lex();
                if (loops == NULL) {
                    emit_error("WEND without WHILE");
                } else if (loops->type != NESTED_WHILE) {
                    emit_error("bad nested WEND");
                } else {
                    sprintf(temp, INTERNAL_PREFIX "%d", loops->label_loop);
                    generic_jump(temp);
                    sprintf(temp, INTERNAL_PREFIX "%d", loops->label_exit);
                    generic_label(temp);
                    popping = loops;
                    loops = loops->next;
                    free(popping);
                }
            } else if (strcmp(name, "DO") == 0) {
                int label_loop;
                int label_exit;
                int type;
                struct loop *new_loop;
                
                get_lex();
                label_loop = next_local++;
                label_exit = next_local++;
                sprintf(temp, INTERNAL_PREFIX "%d", label_loop);
                generic_label(temp);
                new_loop = malloc(sizeof(struct loop));
                if (new_loop == NULL) {
                    fprintf(stderr, "Out of memory\n");
                    exit(EXIT_FAILURE);
                }
                if (lex == C_NAME && strcmp(name, "WHILE") == 0) {
                    get_lex();
                    type = evaluate_expression(0, 0, label_exit);
                    new_loop->var[0] = '1'; /* Uses exit label */
                    new_loop->type = NESTED_DO;     /* Condition at top */
                } else if (lex == C_NAME && strcmp(name, "UNTIL") == 0) {
                    int label_temp = next_local++;
                    
                    get_lex();
                    type = evaluate_expression(0, 0, label_temp);
                    /* Let optimizer to solve this =P */
                    sprintf(temp, INTERNAL_PREFIX "%d", label_exit);
                    generic_jump(temp);
                    sprintf(temp, INTERNAL_PREFIX "%d", label_temp);
                    generic_label(temp);
                    new_loop->var[0] = '1'; /* Uses exit label */
                    new_loop->type = NESTED_DO;  /* Condition at top */
                } else {
                    new_loop->var[0] = '\0'; /* Doesn't use exit label (yet) */
                    new_loop->type = NESTED_DO_LOOP;  /* Condition at bottom */
                }
                new_loop->step = NULL;
                new_loop->final = NULL;
                new_loop->label_loop = label_loop;
                new_loop->label_exit = label_exit;
                new_loop->next = loops;
                loops = new_loop;
            } else if (strcmp(name, "LOOP") == 0) {
                struct loop *popping;
                
                get_lex();
                if (loops == NULL) {
                    emit_error("LOOP without DO");
                } else if (loops->type == NESTED_DO) {
                    sprintf(temp, INTERNAL_PREFIX "%d", loops->label_loop);
                    generic_jump(temp);
                    sprintf(temp, INTERNAL_PREFIX "%d", loops->label_exit);
                    generic_label(temp);
                    popping = loops;
                    loops = loops->next;
                    free(popping);
                } else if (loops->type == NESTED_DO_LOOP) {
                    int type;
                    
                    if (lex == C_NAME && strcmp(name, "WHILE") == 0) {
                        int label_temp = next_local++;
                        
                        get_lex();
                        type = evaluate_expression(0, 0, label_temp);
                        /* Let optimizer to solve this =P */
                        sprintf(temp, INTERNAL_PREFIX "%d", loops->label_loop);
                        generic_jump(temp);
                        sprintf(temp, INTERNAL_PREFIX "%d", label_temp);
                        generic_label(temp);
                    } else if (lex == C_NAME && strcmp(name, "UNTIL") == 0) {
                        get_lex();
                        type = evaluate_expression(0, 0, loops->label_loop);
                    } else {
                        emit_error("LOOP without condition");
                    }
                    if (loops->var[0] == '1') {  /* Uses exit label? */
                        sprintf(temp, INTERNAL_PREFIX "%d", loops->label_exit);
                        generic_label(temp);
                    }
                    popping = loops;
                    loops = loops->next;
                    free(popping);
                } else {
                    emit_error("bad nested LOOP");
                }
            } else if (strcmp(name, "SELECT") == 0) {
                int label_exit;
                int type;
                struct loop *new_loop;
                struct node *tree;
                
                get_lex();
                label_exit = next_local++;
                new_loop = malloc(sizeof(struct loop));
                if (new_loop == NULL) {
                    fprintf(stderr, "Out of memory\n");
                    exit(EXIT_FAILURE);
                }
                new_loop->type = NESTED_SELECT;
                if (lex == C_NAME && strcmp(name, "CASE") == 0) {
                    get_lex();
                    
                    optimized = 0;
                    tree = evaluate_level_0(&type);
                    if (type & TYPE_SIGNED) {
                        if ((type & MAIN_TYPE) == TYPE_8)
                            tree = node_create(N_XOR8, 0, tree, node_create(N_NUM8, 0x80, NULL, NULL));
                        else
                            tree = node_create(N_XOR16, 0, tree, node_create(N_NUM16, 0x8000, NULL, NULL));
                    }
                    node_label(tree);
                    /*    node_visual(tree); */ /* Debugging */
                    node_generate(tree, 0);
                    node_delete(tree);
                    new_loop->var[0] = type & (MAIN_TYPE | TYPE_SIGNED); /* Type of data */
                } else {
                    emit_error("missing CASE after SELECT");
                    new_loop->var[0] = TYPE_8;
                }
                new_loop->step = NULL;
                new_loop->final = NULL;
                new_loop->label_loop = 0;
                new_loop->label_exit = label_exit;
                new_loop->next = loops;
                loops = new_loop;
            } else if (strcmp(name, "CASE") == 0) {
                get_lex();
                if (loops == NULL || loops->type != NESTED_SELECT) {
                    emit_error("CASE without SELECT CASE");
                } else {
                    if (loops->label_loop != 0) {
                        sprintf(temp, INTERNAL_PREFIX "%d", loops->label_exit);
                        generic_jump(temp);
                        sprintf(temp, INTERNAL_PREFIX "%d", loops->label_loop);
                        generic_label(temp);
                    }
                    if (lex == C_NAME && strcmp(name, "ELSE") == 0) {
                        get_lex();
                        if (loops->label_loop == 0) {
                            emit_error("More than one CASE ELSE");
                        } else {
                            loops->label_loop = 0;
                        }
                    } else {
                        struct node *tree;
                        int type;
                        int min;
                        int max;
                        
                        optimized = 0;
                        tree = evaluate_level_0(&type);
                        if ((loops->var[0] & MAIN_TYPE) == TYPE_8 && (type & MAIN_TYPE) == TYPE_16) {
                            tree = node_create(N_REDUCE16, 0, tree, NULL);
                            type = TYPE_8;
                        } else if ((loops->var[0] & MAIN_TYPE) == TYPE_16 && (type & MAIN_TYPE) == TYPE_8) {
                            tree = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
                            type = TYPE_16;
                        }
                        if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                            emit_error("Not a constant expression in CASE");
                            min = 0;
                        } else {
                            min = tree->value;
                        }
                        max = min;
                        node_delete(tree);
                        if (lex == C_NAME && strcmp(name, "TO") == 0) {
                            get_lex();
                            optimized = 0;
                            tree = evaluate_level_0(&type);
                            if (loops->var[0] == TYPE_8 && (type & MAIN_TYPE) == TYPE_16) {
                                tree = node_create(N_REDUCE16, 0, tree, NULL);
                                type = TYPE_8;
                            } else if (loops->var[0] == TYPE_16 && (type & MAIN_TYPE) == TYPE_8) {
                                tree = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, tree, NULL);
                                type = TYPE_16;
                            }
                            if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                                emit_error("Not a constant expression in CASE TO");
                            } else {
                                max = tree->value;
                            }
                            node_delete(tree);
                        }
                        if (loops->var[0] == (TYPE_8 | TYPE_SIGNED)) {
                            min ^= 0x80;
                            max ^= 0x80;
                        } else if (loops->var[0] == (TYPE_16 | TYPE_SIGNED)) {
                            min ^= 0x8000;
                            max ^= 0x8000;
                        }
                        if (min > max) {
                            emit_error("Maximum range of CASE is lesser than minimum");
                        }
                        loops->label_loop = next_local++;
                        sprintf(temp, INTERNAL_PREFIX "%d", loops->label_loop);
                        if (type == TYPE_8)
                            generic_comparison_8bit(min, max, temp);
                        else
                            generic_comparison_16bit(min, max, temp);
                    }
                }
            } else if (strcmp(name, "EXIT") == 0) {
                struct loop *loop_explorer;
                int loop_type;
                
                get_lex();
                if (lex != C_NAME) {
                    emit_error("missing EXIT type (WHILE/FOR/DO/SELECT)");
                    loop_type = -1;
                } else if (strcmp(name, "FOR") == 0) {
                    get_lex();
                    loop_type = NESTED_FOR;
                } else if (strcmp(name, "WHILE") == 0) {
                    get_lex();
                    loop_type = NESTED_WHILE;
                } else if (strcmp(name, "DO") == 0) {
                    get_lex();
                    loop_type = NESTED_DO;
                } else if (strcmp(name, "SELECT") == 0) {
                    get_lex();
                    loop_type = NESTED_SELECT;
                } else {
                    emit_error("only supported EXIT WHILE/FOR/DO/SELECT");
                    get_lex();
                    loop_type = -1;
                }
                if (loop_type != -1) {
                    loop_explorer = loops;
                    while (loop_explorer != NULL) {
                        if (loop_type == NESTED_DO) {
                            if (loop_explorer->type == NESTED_DO_LOOP)
                                break;
                        }
                        if (loop_explorer->type == loop_type)
                            break;
                        loop_explorer = loop_explorer->next;
                    }
                    if (loop_explorer == NULL) {
                        if (loop_type == NESTED_FOR) {
                            emit_error("EXIT FOR without FOR");
                        } else if (loop_type == NESTED_WHILE) {
                            emit_error("EXIT WHILE without WHILE");
                        } else if (loop_type == NESTED_DO) {
                            emit_error("EXIT DO without DO");
                        } else if (loop_type == NESTED_SELECT) {
                            emit_error("EXIT SELECT without SELECT");
                        }
                    } else {
                        if (loop_type == NESTED_FOR) {
                            if (loop_explorer->label_exit == 0)
                                loop_explorer->label_exit = next_local++;
                            sprintf(temp, INTERNAL_PREFIX "%d", loop_explorer->label_exit);
                            generic_jump(temp);
                        } else if (loop_type == NESTED_WHILE) {
                            sprintf(temp, INTERNAL_PREFIX "%d", loop_explorer->label_exit);
                            generic_jump(temp);
                        } else if (loop_type == NESTED_DO) {
                            loop_explorer->var[0] = '1';
                            sprintf(temp, INTERNAL_PREFIX "%d", loop_explorer->label_exit);
                            generic_jump(temp);
                        } else if (loop_type == NESTED_SELECT) {
                            sprintf(temp, INTERNAL_PREFIX "%d", loop_explorer->label_exit);
                            generic_jump(temp);
                        }
                    }
                }
            } else if (strcmp(name, "REM") == 0) {
                line_pos = line_size;
                get_lex();
            } else if (strcmp(name, "RESTORE") == 0) {
                get_lex();
                if (lex != C_NAME) {
                    emit_error("bad syntax for RESTORE");
                } else {
                    label = label_search(name);
                    if (label == NULL) {
                        label = label_add(name);
                    }
                    if (target == CPU_6502) {
                        sprintf(temp, "#" LABEL_PREFIX "%s", name);
                        cpu6502_1op("LDA", temp);
                        strcat(temp, ">>8");
                        cpu6502_1op("LDY", temp);
                        cpu6502_1op("STA", "read_pointer");
                        cpu6502_1op("STY", "read_pointer+1");
                    } else if (target == CPU_9900) {
                        sprintf(temp, LABEL_PREFIX "%s", name);
                        cpu9900_2op("li", "r0", temp);
                        cpu9900_2op("mov", "r0", "@read_pointer");
                    } else {
                        sprintf(temp, LABEL_PREFIX "%s", name);
                        cpuz80_2op("LD", "HL", temp);
                        cpuz80_2op("LD", "(read_pointer)", "HL");
                    }
                    get_lex();
                }
            } else if (strcmp(name, "READ") == 0) {
                int c;
                
                get_lex();
                if (lex == C_NAME && strcmp(name, "BYTE") == 0) {
                    get_lex();
                    c = 2;
                } else {
                    c = 1;
                }
                while (1) {
                    compile_assignment(c);
                    if (lex != C_COMMA)
                        break;
                    get_lex();
                }
            } else if (strcmp(name, "DATA") == 0) {
                struct node *tree;
                int c = 0;
                
                generic_dump();
                get_lex();
                if (lex == C_NAME && strcmp(name, "BYTE") == 0) {
                    int d;
                    
                    get_lex();
                    while (1) {
                        if (lex == C_STRING) {
                            for (d = 0; d < name_size; d++) {
                                if (c == 0) {
                                    if (target == CPU_9900) {
                                        fprintf(output, "\tbyte ");
                                    } else {
                                        fprintf(output, "\tDB ");
                                    }
                                } else {
                                    fprintf(output, ",");
                                }
                                if (target == CPU_9900) {
                                    fprintf(output, ">%02x", name[d] & 0xff);
                                } else {
                                    fprintf(output, "$%02x", name[d] & 0xff);
                                }
                                if (c == 7) {
                                    fprintf(output, "\n");
                                    c = 0;
                                } else {
                                    c++;
                                }
                            }
                            get_lex();
                        } else {
                            tree = evaluate_level_0(&type);
                            if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                                emit_error("not a constant expression in CONST");
                            } else {
                                value = tree->value;
                            }
                            node_delete(tree);
                            tree = NULL;
                            if (c == 0) {
                                if (target == CPU_9900) {
                                    fprintf(output, "\tbyte ");
                                } else {
                                    fprintf(output, "\tDB ");
                                }
                            } else {
                                fprintf(output, ",");
                            }
                            if (target == CPU_9900) {
                                fprintf(output, ">%02x", value & 0xff);
                            } else {
                                fprintf(output, "$%02x", value & 0xff);
                            }
                            if (c == 7) {
                                fprintf(output, "\n");
                                c = 0;
                            } else {
                                c++;
                            }
                        }
                        if (lex != C_COMMA)
                            break;
                        get_lex();
                    }
                    if (c) {
                        fprintf(output, "\n");
                    }
                } else {
                    while (1) {
                        if (lex == C_NAME && strcmp(name, "VARPTR") == 0) {  /* Access to variable/array/label address */
                            int type2;
                            
                            get_lex();
                            check_for_macro();
                            if (lex != C_NAME) {
                                emit_error("missing variable name for VARPTR");
                            } else {
                                if (lex_sneak_peek() == '(') {  /* Indexed access */
                                    struct node *tree;
                                    int index;
                                    struct label *label;
                                    
                                    label = array_search(name);
                                    if (label != NULL) {    /* Found array */
                                    } else {
                                        label = label_search(name);
                                        if (label != NULL) {
                                            if (label->used & LABEL_IS_VARIABLE) {
                                                emit_error("using array but not defined");
                                            }
                                        } else {
                                            label = label_add(name);
                                        }
                                    }
                                    get_lex();
                                    if (lex != C_LPAREN)
                                        emit_error("missing left parenthesis in array access");
                                    else
                                        get_lex();
                                    tree = evaluate_level_0(&type2);
                                    if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                                        index = 0;
                                        emit_error("not a constant expression in array access");
                                    } else {
                                        index = tree->value;
                                    }
                                    if (lex != C_RPAREN)
                                        emit_error("missing right parenthesis in array access");
                                    else
                                        get_lex();
                                    if (c == 0) {
                                        if (target == CPU_9900) {
                                            fprintf(output, "\tdata ");
                                        } else {
                                            fprintf(output, "\tDW ");
                                        }
                                    } else {
                                        fprintf(output, ",");
                                    }
                                    strcpy(assigned, label->name);
                                    if (target == CPU_9900) {
                                        char *p = assigned;
                                        
                                        while (*p) {
                                            if (*p == '#')
                                                *p = '_';
                                            p++;
                                        }
                                    }
                                    fprintf(output, "%s%s+%d", label->length ? ARRAY_PREFIX : LABEL_PREFIX, assigned, label->name[0] == '#' ? index * 2 : index);
                                    if (c == 7) {
                                        fprintf(output, "\n");
                                        c = 0;
                                    } else {
                                        c++;
                                    }
                                    node_delete(tree);
                                    tree = NULL;
                                } else {
                                    if (constant_search(name) != NULL) {
                                        emit_error("constants doesn't have address for VARPTR");
                                        get_lex();
                                    } else {
                                        label = label_search(name);
                                        if (label != NULL && (label->used & LABEL_IS_VARIABLE) == 0) {
                                            char buffer[MAX_LINE_SIZE];
                                            
                                            sprintf(buffer, "variable name '%s' already defined with other purpose", name);
                                            emit_error(buffer);
                                            label = NULL;
                                        }
                                        if (label == NULL) {
                                            check_for_explicit(name);
                                            label = label_add(name);
                                            if (name[0] == '#')
                                                label->used = TYPE_16;
                                            else
                                                label->used = TYPE_8;
                                            label->used |= LABEL_IS_VARIABLE;
                                        }
                                        get_lex();
                                        if (c == 0) {
                                            if (target == CPU_9900) {
                                                fprintf(output, "\tdata ");
                                            } else {
                                                fprintf(output, "\tDW ");
                                            }
                                        } else {
                                            fprintf(output, ",");
                                        }
                                        strcpy(assigned, label->name);
                                        if (target == CPU_9900) {
                                            char *p = assigned;
                                            
                                            while (*p) {
                                                if (*p == '#')
                                                    *p = '_';
                                                p++;
                                            }
                                        }
                                        fprintf(output, "%s%s", LABEL_PREFIX, assigned);
                                        if (c == 7) {
                                            fprintf(output, "\n");
                                            c = 0;
                                        } else {
                                            c++;
                                        }
                                    }
                                }
                            }
                        } else {
                            tree = evaluate_level_0(&type);
                            if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                                emit_error("not a constant expression in CONST");
                            } else {
                                value = tree->value;
                            }
                            node_delete(tree);
                            tree = NULL;
                            if (c == 0) {
                                if (target == CPU_9900) {
                                    fprintf(output, "\tdata ");
                                } else {
                                    fprintf(output, "\tDW ");
                                }
                            } else {
                                fprintf(output, ",");
                            }
                            if (target == CPU_9900) {
                                fprintf(output, ">%04x", value & 0xffff);
                            } else {
                                fprintf(output, "$%04x", value & 0xffff);
                            }
                            if (c == 7) {
                                fprintf(output, "\n");
                                c = 0;
                            } else {
                                c++;
                            }
                        }
                        if (lex != C_COMMA)
                            break;
                        get_lex();
                    }
                    if (c) {
                        fprintf(output, "\n");
                    }
                }
            } else if (strcmp(name, "SIGNED") == 0) {
                struct signedness *c;
                
                get_lex();
                while (1) {
                    if (lex != C_NAME) {
                        emit_error("missing name in SIGNED");
                        break;
                    }
                    c = signed_search(name);
                    if (c != NULL) {
                        emit_error("variable already SIGNED/UNSIGNED");
                    } else {
                        c = signed_add(name);
                    }
                    c->sign = 1;
                    get_lex();
                    if (lex != C_COMMA)
                        break;
                    get_lex();
                }
            } else if (strcmp(name, "UNSIGNED") == 0) {
                struct signedness *c;
                
                get_lex();
                while (1) {
                    if (lex != C_NAME) {
                        emit_error("missing name in UNSIGNED");
                        break;
                    }
                    c = signed_search(name);
                    if (c != NULL) {
                        emit_error("variable already SIGNED/UNSIGNED");
                    } else {
                        c = signed_add(name);
                    }
                    c->sign = 2;
                    get_lex();
                    if (lex != C_COMMA)
                        break;
                    get_lex();
                }
            } else if (strcmp(name, "CONST") == 0) {
                struct constant *c;
                
                get_lex();
                if (lex != C_NAME) {
                    emit_error("name required for constant assignment");
                    return;
                }
                c = constant_search(name);
                if (c != NULL) {
                    emit_error("constant redefined");
                } else {
                    c = constant_add(name);
                }
                strcpy(assigned, name);;
                get_lex();
                if (lex != C_EQUAL) {
                    emit_error("required '=' for constant assignment");
                } else {
                    struct node *tree;
                    int type;
                    
                    get_lex();
                    tree = evaluate_level_0(&type);
                    if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                        emit_error("not a constant expression in CONST");
                    } else {
                        c->value = tree->value;
                    }
                    if (target == CPU_Z80 || target == CPU_6502) {
                        sprintf(temp, CONST_PREFIX "%s:\tequ $%04x", assigned, c->value);
                        fprintf(output, "%s\n", temp);
                    } else if (target == CPU_9900) {
                        sprintf(temp, CONST_PREFIX "%s\tequ >%04x", assigned, c->value);
                        cpu9900_label(temp);    /* Hack */
                    }
                    node_delete(tree);
                    tree = NULL;
                }
            } else if (strcmp(name, "DIM") == 0) {
                char array[MAX_LINE_SIZE];
                struct label *new_array;
                struct node *tree;
                int type;
                int c;
                
                while (1) {
                    get_lex();
                    if (lex != C_NAME) {
                        emit_error("missing name in DIM");
                        break;
                    }
                    strcpy(array, name);
                    get_lex();
                    if (lex == C_LPAREN) {
                        get_lex();
                        tree = evaluate_level_0(&type);
                        if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                            emit_error("not a constant expression in DIM");
                            c = 10;
                        } else {
                            c = tree->value;
                        }
                        node_delete(tree);
                        if (lex != C_RPAREN) {
                            emit_error("missing right parenthesis in DIM");
                        } else {
                            get_lex();
                        }
                        new_array = array_search(array);
                        if (new_array != NULL) {
                            emit_error("array already defined");
                        } else {
                            new_array = array_add(array);
                            new_array->length = c;
                        }
                    } else {
                        label = label_add(array);
                        if (array[0] == '#')
                            label->used = TYPE_16;
                        else
                            label->used = TYPE_8;
                        label->used |= LABEL_IS_VARIABLE;
                    }
                    if (lex != C_COMMA)
                        break;
                }
            } else if (strcmp(name, "ON") == 0) {
                struct label *label;
                int table;
                int c;
                int max_value;
                int gosub;
                int fast;
                struct label *options[256];
                int new_label;
                int type;
                
                get_lex();
                if (lex == C_NAME && strcmp(name, "FRAME") == 0) {  /* Frame-driven games */
                    get_lex();
                    if (lex != C_NAME || strcmp(name, "GOSUB") != 0) {
                        emit_error("Bad syntax for ON FRAME GOSUB");
                    }
                    get_lex();
                    if (lex != C_NAME) {
                        emit_error("Missing label for ON FRAME GOSUB");
                    }
                    if (frame_drive != NULL) {
                        emit_error("More than one ON FRAME GOSUB");
                    }
                    label = label_search(name);
                    if (label == NULL) {
                        label = label_add(name);
                    }
                    label->used |= LABEL_USED;
                    label->used |= LABEL_CALLED_BY_GOSUB;
                    frame_drive = label;
                    get_lex();
                } else if (lex == C_NAME && strcmp(name, "LINE") == 0) {    /* Interrupt in raster line */
                    get_lex();
                    if (lex != C_NAME || strcmp(name, "GOSUB") != 0) {
                        emit_error("Bad syntax for ON LINE GOSUB");
                    }
                    get_lex();
                    if (lex != C_NAME) {
                        emit_error("Missing label for ON LINE GOSUB");
                    }
                    if (line_drive != NULL) {
                        emit_error("More than one ON LINE GOSUB");
                    }
                    label = label_search(name);
                    if (label == NULL) {
                        label = label_add(name);
                    }
                    label->used |= LABEL_USED;
                    label->used |= LABEL_CALLED_BY_GOSUB;
                    line_drive = label;
                    get_lex();
                    if (machine != SMS)
                        emit_error("ON LINE GOSUB only available in Sega Master System");
                } else if (lex == C_NAME && strcmp(name, "PAUSE") == 0) {    /* Interrupt in pause */
                    get_lex();
                    if (lex != C_NAME || strcmp(name, "GOSUB") != 0) {
                        emit_error("Bad syntax for ON PAUSE GOSUB");
                    }
                    get_lex();
                    if (lex != C_NAME) {
                        emit_error("Missing label for ON PAUSE GOSUB");
                    }
                    if (pause_drive != NULL) {
                        emit_error("More than one ON PAUSE GOSUB");
                    }
                    label = label_search(name);
                    if (label == NULL) {
                        label = label_add(name);
                    }
                    label->used |= LABEL_USED;
                    label->used |= LABEL_CALLED_BY_GOSUB;
                    pause_drive = label;
                    get_lex();
                    if (machine != SMS && machine != SG1000)
                        emit_error("ON PAUSE GOSUB only available in Sega consoles");
                } else {
                    type = evaluate_expression(0, 0, 0);
                    fast = 0;
                    if (lex == C_NAME && strcmp(name, "FAST") == 0) {
                        get_lex();
                        fast = 1;
                    }
                    gosub = 0;
                    if (lex != C_NAME || (strcmp(name, "GOTO") != 0 && strcmp(name, "GOSUB") != 0)) {
                        emit_error("required GOTO or GOSUB after ON");
                    } else if (strcmp(name, "GOTO") == 0) {
                        get_lex();
                    } else if (strcmp(name, "GOSUB") == 0) {
                        get_lex();
                        gosub = 1;
                    }
                    max_value = 0;
                    while (1) {
                        if (max_value == sizeof(options) / sizeof(struct label *)) {
                            emit_error("too many options for ON statement");
                            max_value--;
                        }
                        if (lex == C_NAME) {
                            label = label_search(name);
                            if (label == NULL) {
                                label = label_add(name);
                            }
                            label->used |= LABEL_USED;
                            if (gosub != 0) {
                                label->used |= LABEL_CALLED_BY_GOSUB;
                            } else {
                                label->used |= LABEL_CALLED_BY_GOTO;
                            }
                            options[max_value++] = label;
                            get_lex();
                        } else {
                            options[max_value++] = NULL;
                        }
                        if (lex != C_COMMA)
                            break;
                        get_lex();
                    }
                    table = next_local++;
                    new_label = next_local++;
                    if (fast == 0) {
                        if (target == CPU_6502) {
                            if ((type & MAIN_TYPE) == TYPE_8) {
                                cpu6502_1op("STA", "temp");
                                cpu6502_1op("LDY", "#0");
                                cpu6502_1op("STY", "temp+1");
                                sprintf(temp, "#%d", max_value);
                                cpu6502_1op("CMP", temp);
                            } else {
                                cpu6502_1op("STA", "temp");
                                cpu6502_1op("STY", "temp+1");
                                sprintf(temp, "#%d", max_value);
                                cpu6502_1op("LDA", "temp");
                                cpu6502_noop("SEC");
                                cpu6502_1op("SBC", temp);
                                cpu6502_1op("LDA", "temp+1");
                                strcat(temp, ">>8");
                                cpu6502_1op("SBC", temp);
                            }
                            sprintf(temp, INTERNAL_PREFIX "%d", new_label);
                            cpu6502_1op("BCS.L", temp);
                        } else if (target == CPU_9900) {
                            if ((type & MAIN_TYPE) == TYPE_8) {
                                sprintf(temp, "%d   ; %d*256", max_value*256, max_value);
                                cpu9900_2op("ci", "r0", temp);
                            } else {
                                sprintf(temp, "%d", max_value);
                                cpu9900_2op("ci", "r0", temp);
                            }
                            sprintf(temp, "@" INTERNAL_PREFIX "%d", new_label);
                            sprintf(temp + 100, INTERNAL_PREFIX "%d", next_local++);
                            cpu9900_1op("jl", temp + 100);
                            cpu9900_1op("b", temp);
                            cpu9900_label(temp + 100);
                        } else {
                            if ((type & MAIN_TYPE) == TYPE_8) {
                                sprintf(temp, "%d", max_value);
                                cpuz80_1op("CP", temp);
                            } else {
                                sprintf(temp, "%d", max_value);
                                cpuz80_2op("LD", "DE", temp);
                                cpuz80_1op("OR", "A");
                                cpuz80_2op("SBC", "HL", "DE");
                                cpuz80_2op("ADD", "HL", "DE");
                            }
                            sprintf(temp, INTERNAL_PREFIX "%d", new_label);
                            cpuz80_2op("JP", "NC", temp);
                        }
                    }
                    if (gosub) {
                        if (target == CPU_6502) {
                            sprintf(temp, "#(" INTERNAL_PREFIX "%d-1)>>8", new_label);
                            cpu6502_1op("LDA", temp);
                            cpu6502_noop("PHA");
                            sprintf(temp, "#" INTERNAL_PREFIX "%d-1", new_label);
                            cpu6502_1op("LDA", temp);
                            cpu6502_noop("PHA");
                        } else if (target == CPU_9900) {
                            sprintf(temp, INTERNAL_PREFIX "%d", new_label);
                            cpu9900_2op("li", "r1", temp);
                            cpu9900_1op("dect", "r10");   /* stack manipulation */
                            cpu9900_2op("mov", "r1", "*r10");
                        } else {
                            sprintf(temp, INTERNAL_PREFIX "%d", new_label);
                            cpuz80_2op("LD", "DE", temp);
                            cpuz80_1op("PUSH", "DE");
                        }
                    }
                    if (target == CPU_6502) {
                        cpu6502_1op("LDA", "temp");
                        cpu6502_1op("ASL", "A");
                        cpu6502_1op("ROL", "temp+1");
                        cpu6502_noop("CLC");
                        sprintf(temp, "#" INTERNAL_PREFIX "%d", table);
                        cpu6502_1op("ADC", temp);
                        cpu6502_1op("STA", "temp");
                        cpu6502_1op("LDA", "temp+1");
                        strcat(temp, ">>8");
                        cpu6502_1op("ADC", temp);
                        cpu6502_1op("STA", "temp+1");
                        cpu6502_1op("LDY", "#0");
                        cpu6502_1op("LDA", "(temp),Y");
                        cpu6502_1op("STA", "temp2");
                        cpu6502_noop("INY");
                        cpu6502_1op("LDA", "(temp),Y");
                        cpu6502_1op("STA", "temp2+1");
                        cpu6502_1op("JMP", "(temp2)");
                    } else if (target == CPU_9900) {
                        if ((type & MAIN_TYPE) == TYPE_8) {
                            cpu9900_2op("srl", "r0", "8");
                        }
                        cpu9900_2op("sla", "r0", "1");
                        cpu9900_2op("mov", "r0", "r1");
                        sprintf(temp, "@" INTERNAL_PREFIX "%d(r1)", table);
                        cpu9900_2op("mov", temp, "r0");
                        cpu9900_1op("b", "*r0");
                    } else {
                        if ((type & MAIN_TYPE) == TYPE_8) {
                            cpuz80_2op("LD", "L", "A");
                            if (type & TYPE_SIGNED) {
                                cpuz80_noop("RLA");
                                cpuz80_2op("SBC", "A", "A");
                                cpuz80_2op("LD", "H", "A");
                            } else {
                                cpuz80_2op("LD", "H", "0");
                            }
                        }
                        cpuz80_2op("ADD", "HL", "HL");
                        sprintf(temp, INTERNAL_PREFIX "%d", table);
                        cpuz80_2op("LD", "DE", temp);
                        cpuz80_2op("ADD", "HL", "DE");
                        cpuz80_2op("LD", "A", "(HL)");
                        cpuz80_1op("INC", "HL");
                        cpuz80_2op("LD", "H", "(HL)");
                        cpuz80_2op("LD", "L", "A");
                        cpuz80_1op("JP", "(HL)");
                    }
                    sprintf(temp, INTERNAL_PREFIX "%d", table);
                    generic_label(temp);
                    for (c = 0; c < max_value; c++) {
                        if (options[c] != NULL) {
                            sprintf(temp, LABEL_PREFIX "%s", options[c]->name);
                        } else {
                            sprintf(temp, INTERNAL_PREFIX "%d", new_label);
                        }
                        if (target == CPU_6502)
                            cpu6502_1op("DW", temp);
                        else if (target == CPU_9900)
                            cpu9900_1op("data", temp);
                        else
                            cpuz80_1op("DW", temp);
                    }
                    sprintf(temp, INTERNAL_PREFIX "%d", new_label);
                    generic_label(temp);
                }
            } else if (strcmp(name, "OPTION") == 0) {
                get_lex();
                if (lex != C_NAME) {
                    emit_error("required name after OPTION");
                } else if (strcmp(name, "EXPLICIT") == 0) {
                    get_lex();
                    if (lex == C_NAME && strcmp(name, "ON") == 0) {
                        get_lex();
                        option_explicit = 1;
                    } else if (lex == C_NAME && strcmp(name, "OFF") == 0) {
                        get_lex();
                        option_explicit = 0;
                    } else {
                        option_explicit = 1;
                    }
                } else if (strcmp(name, "WARNINGS") == 0) {
                    get_lex();
                    if (lex == C_NAME && strcmp(name, "ON") == 0) {
                        get_lex();
                        option_warnings = 1;
                    } else if (lex == C_NAME && strcmp(name, "OFF") == 0) {
                        get_lex();
                        option_warnings = 0;
                    } else {
                        emit_error("missing ON/OFF in OPTION WARNINGS");
                    }
                } else if (strcmp(name, "FM") == 0) {
                    if (machine != MSX && machine != MSX2 && machine != SMS)
                        emit_warning("OPTION FM only works for MSX/MSX2/SMS");
                    get_lex();
                    if (lex == C_NAME && strcmp(name, "ON") == 0) {
                        get_lex();
                        option_fm = 1;
                    } else if (lex == C_NAME && strcmp(name, "OFF") == 0) {
                        get_lex();
                        option_fm = 0;
                    } else {
                        emit_error("missing ON/OFF in OPTION FM");
                    }
                } else {
                    emit_error("non-recognized OPTION");
                }
            } else if (strcmp(name, "DEF") == 0) {     /* Function definition (macro in CVBasic) */
                char function[MAX_LINE_SIZE];
                int total_arguments;
                char *arguments[32];
                struct macro *macro;
                int c;
                
                get_lex();
                if (lex != C_NAME || strcmp(name, "FN") != 0) {
                    emit_error("syntax error for DEF FN");
                } else {
                    get_lex();
                    if (lex != C_NAME) {
                        emit_error("missing function name for DEF FN");
                    } else if (macro_search(name) != NULL) {
                        emit_error("DEF FN name already defined");
                    } else {
                        strcpy(function, name);
                        get_lex();
                        total_arguments = 0;
                        if (lex == C_LPAREN) {
                            get_lex();
                            while (1) {
                                if (lex != C_NAME) {
                                    emit_error("syntax error in argument list for DEF FN");
                                    break;
                                }
                                if (total_arguments == 32) {
                                    emit_error("More than 32 arguments in DEF FN");
                                    break;
                                }
                                arguments[total_arguments] = malloc(strlen(name) + 1);
                                if (arguments[total_arguments] == NULL) {
                                    emit_error("Out of memory in DEF FN");
                                    break;
                                }
                                strcpy(arguments[total_arguments], name);
                                total_arguments++;
                                get_lex();
                                if (lex == C_COMMA) {
                                    get_lex();
                                } else if (lex == C_RPAREN) {
                                    get_lex();
                                    break;
                                } else {
                                    emit_error("syntax error in argument list for DEF FN");
                                    break;
                                }
                            }
                        }
                        macro = macro_add(function);
                        macro->total_arguments = total_arguments;
                        if (lex != C_EQUAL) {
                            emit_error("missing = in DEF FN");
                        } else {
                            get_lex();
                            while (lex != C_END) {
                                if (lex == C_ERR) {
                                    emit_error("bad syntax inside DEF FN replacement text");
                                    break;
                                }
                                if (lex == C_NAME) {
                                    for (c = 0; c < total_arguments; c++) {
                                        if (strcmp(arguments[c], name) == 0)
                                            break;
                                    }
                                    if (c < total_arguments) {
                                        lex = C_ERR;
                                        value = c;
                                        name[0] = '\0';
                                    }
                                }
                                if (macro->length >= macro->max_length) {
                                    macro->definition = realloc(macro->definition, (macro->max_length + 1) * 2 * sizeof(struct macro_def));
                                    if (macro->definition == NULL) {
                                        emit_error("Out of memory in DEF FN");
                                        break;
                                    }
                                    macro->max_length = (macro->max_length + 1) * 2;
                                }
                                macro->definition[macro->length].lex = lex;
                                if (lex == C_STRING)
                                    value = name_size;
                                macro->definition[macro->length].value = value;
                                if (lex == C_STRING)
                                    macro->definition[macro->length].name = malloc(name_size + 1);
                                else
                                    macro->definition[macro->length].name = malloc(strlen(name) + 1);
                                if (macro->definition[macro->length].name == NULL) {
                                    emit_error("Out of memory in DEF FN");
                                    break;
                                }
                                if (lex == C_STRING) {
                                    if (value)
                                        memcpy(macro->definition[macro->length].name, name, value);
                                } else {
                                    strcpy(macro->definition[macro->length].name, name);
                                }
                                macro->length++;
                                get_lex();
                            }
                        }
                    }
                }

            /*
             ** Non-portable language
             */
            } else if (strcmp(name, "POKE") == 0) {
                struct node *address;
                struct node *value;
                
                get_lex();
                address = evaluate_save_expression(1, TYPE_16);
                if (lex == C_COMMA)
                    get_lex();
                else
                    emit_error("missing comma in POKE");
                value = evaluate_save_expression(1, TYPE_8);
                if (target == CPU_6502) {
                    node_generate(value, 0);
                    cpu6502_noop("PHA");
                    node_generate(address, 0);
                    cpu6502_1op("STA", "temp");
                    cpu6502_1op("STY", "temp+1");
                    cpu6502_noop("PLA");
                    cpu6502_1op("LDY", "#0");
                    cpu6502_1op("STA", "(temp),Y");
                } else if (target == CPU_9900) {
                    node_generate(value, 0);
                    cpu9900_1op("dect", "r10");
                    cpu9900_2op("mov", "r0", "*r10");
                    node_generate(address, 0);
                    cpu9900_2op("mov", "*r10+", "r1");
                    cpu9900_2op("movb","r1","*r0");
                } else {
                    if ((value->regs & REG_HL) == 0) {
                        node_generate(address, 0);
                        node_generate(value, 0);
                    } else if ((address->regs & REG_A) == 0) {
                        node_generate(value, 0);
                        node_generate(address, 0);
                    } else {
                        node_generate(address, 0);
                        cpuz80_1op("PUSH", "HL");
                        node_generate(value, 0);
                        cpuz80_1op("POP", "HL");
                    }
                    cpuz80_2op("LD", "(HL)", "A");
                }
                node_delete(address);
                node_delete(value);
            } else if (strcmp(name, "VPOKE") == 0) {
                struct node *address;
                struct node *value;
                
                get_lex();
                address = evaluate_save_expression(1, TYPE_16);
                if (lex == C_COMMA)
                    get_lex();
                else
                    emit_error("missing comma in VPOKE");
                value = evaluate_save_expression(1, TYPE_8);
                if (target == CPU_6502) {
                    if (machine == NES) {
                        node_generate(value, 0);
                        cpu6502_noop("PHA");
                        node_generate(address, 0);
                        cpu6502_1op("STA", "temp");
                        cpu6502_1op("STY", "temp+1");
                        cpu6502_noop("PLA");
                        cpu6502_noop("TAX");
                        cpu6502_1op("LDA", "temp");
                        cpu6502_1op("JSR", "WRTVRM");
                    } else {
                        node_generate(value, 0);
                        cpu6502_noop("PHA");
                        node_generate(address, 0);
                        cpu6502_1op("STA", "temp");
                        cpu6502_1op("STY", "temp+1");
                        cpu6502_noop("PLA");
                        cpu6502_noop("TAX");
                        cpu6502_1op("LDA", "temp");
                        generic_interrupt_disable();
                        cpu6502_1op("JSR", "WRTVRM");
                        generic_interrupt_enable();
                    }
                } else if (target == CPU_9900) {
                    node_generate(value, 0);
                    cpu9900_1op("dect", "r10");
                    cpu9900_2op("mov", "r0", "*r10");
                    node_generate(address, 0);
                    cpu9900_2op("mov", "*r10+", "r2");
                    generic_interrupt_disable();
                    cpu9900_1op("bl","@JSR");
                    cpu9900_1op("data", "WRTVRM");
                    generic_interrupt_enable();
                } else {
                    if ((value->regs & REG_HL) == 0) {
                        node_generate(address, 0);
                        node_generate(value, 0);
                    } else if ((address->regs & REG_A) == 0) {
                        node_generate(value, 0);
                        node_generate(address, 0);
                    } else {
                        node_generate(address, 0);
                        cpuz80_1op("PUSH", "HL");
                        node_generate(value, 0);
                        cpuz80_1op("POP", "HL");
                    }
                    generic_interrupt_disable();
                    cpuz80_1op("CALL", "WRTVRM");
                    generic_interrupt_enable();
                }
                node_delete(address);
                node_delete(value);
            } else if (strcmp(name, "CLS") == 0) {
                get_lex();
                generic_call("cls");
            } else if (strcmp(name, "WAIT") == 0) {
                get_lex();
                if (machine == SORD || machine == EINSTEIN || machine == CREATIVISION || machine == NES || machine == TI994A || machine == SMS) {
                    generic_call("wait");
                } else if (machine == COLECOVISION || machine == COLECOVISION_SGM) {
                    cpuz80_noop("DB $76+COLECO_SPINNER*$59");   /* HALT or RST $08 */
                } else {
                    cpuz80_noop("HALT");
                }
            } else if (strcmp(name, "OUT") == 0) {
                struct node *port;
                struct node *value;
                
                get_lex();
                port = evaluate_save_expression(1, TYPE_8);
                if (lex == C_COMMA)
                    get_lex();
                else
                    emit_error("missing comma in OUT");
                value = evaluate_save_expression(1, TYPE_8);
                if (target == CPU_6502) {
                    emit_warning("Ignoring OUT (not supported for 6502)");
                } else if (target == CPU_9900) {
                    /*
                     ** We don't have ports (though we could map this to CRU)
                     ** however, since it seems OUT is the CVBasic way to directly
                     ** access the sound chip, we'll check for OUT $FF and map that
                     ** over.
                     */
                    if (port->type == N_NUM8 && port->value == 0xff) {
                        node_generate(value, 0);
                        cpu9900_2op("movb", "r0", "@SOUND");
                    } else {
                        emit_warning("OUT to $ff for audio is the only supported use.");
                    }
                } else {
                    node_generate(port, 0);
                    cpuz80_2op("LD", "C", "A");
                    if ((value->regs & REG_C) == 0) {
                        node_generate(value, 0);
                    } else {
                        cpuz80_1op("PUSH", "BC");
                        node_generate(value, 0);
                        cpuz80_1op("POP", "BC");
                    }
                    cpuz80_2op("OUT", "(C)", "A");
                }
                node_delete(port);
                node_delete(value);
            } else if (strcmp(name, "PRINT") == 0) {
                int label;
                int label2;
                int c;
                int start;
                int cursor_value;
                int cursor_pos;
                struct node *tree;
                
                get_lex();
                label2 = 0;
                start = 1;
                cursor_value = 0;
                cursor_pos = 0;
                if (lex == C_NAME && strcmp(name, "AT") == 0) {
                    get_lex();
                    tree = evaluate_save_expression(1, TYPE_16);
                    if (machine == SMS) {
                        tree = node_create(N_MUL16, 0, tree, node_create(N_NUM16, 2, NULL, NULL));
                    }
                    if (target == CPU_6502) {
                        if (tree->type == N_NUM16) {
                            cursor_value = 2;
                            cursor_pos = tree->value;
                        } else {
                            node_generate(tree, 0);
                            cursor_value = 1;
                        }
                    } else if (target == CPU_9900) {
                        node_generate(tree, 0);
                        cpu9900_2op("mov", "r0", "@cursor");
                    } else {
                        node_generate(tree, 0);
                        cpuz80_2op("LD", "(cursor)", "HL");
                    }
                    start = 0;
                }
                while (1) {
                    if (!start) {
                        if (lex != C_COMMA) {
                            if (target == CPU_6502) {
                                if (cursor_value) {
                                    if (cursor_value == 2) {
                                        sprintf(temp, "#%d", cursor_pos & 0xff);
                                        cpu6502_1op("LDA", temp);
                                        sprintf(temp, "#%d", cursor_pos >> 8);
                                        cpu6502_1op("LDY", temp);
                                    }
                                    cpu6502_1op("STA", "cursor");
                                    cpu6502_1op("STY", "cursor+1");
                                }
                            }
                            break;
                        }
                        get_lex();
                    }
                    start = 0;
                    if (lex == C_STRING) {
                        if (name_size) {
                            if (target == CPU_6502) {
                                if (cursor_value) {
                                    if (cursor_value == 2) {
                                        generic_call("print_string_cursor_constant");
                                        generic_dump();
                                        fprintf(output, "\tDB $%02x,$%02x,$%02x\n", cursor_pos & 0xff, (cursor_pos >> 8) & 0xff, name_size);
                                    } else {
                                        generic_call("print_string_cursor");
                                        generic_dump();
                                        fprintf(output, "\tDB $%02x\n", name_size);
                                    }
                                } else {
                                    generic_call("print_string");
                                    generic_dump();
                                    fprintf(output, "\tDB $%02x\n", name_size);
                                }
                            } else if (target == CPU_9900) {
                                label = next_local++;
                                label2 = next_local++;
                                sprintf(temp, INTERNAL_PREFIX "%d", label);
                                cpu9900_2op("li","r2",temp);
                                sprintf(temp, "%d", name_size);
                                cpu9900_2op("li","r3",temp);    /* yes, as 16 bit */
                                generic_call("print_string");
                                sprintf(temp, INTERNAL_PREFIX "%d", label2);
                                generic_jump(temp);
                                sprintf(temp, INTERNAL_PREFIX "%d", label);
                                generic_label(temp);
                                generic_dump();
                            } else {
                                label = next_local++;
                                label2 = next_local++;
                                sprintf(temp, INTERNAL_PREFIX "%d", label);
                                cpuz80_2op("LD", "HL", temp);
                                sprintf(temp, "%d", name_size);
                                cpuz80_2op("LD", "A", temp);
                                generic_call("print_string");
                                sprintf(temp, INTERNAL_PREFIX "%d", label2);
                                if (name_size < 126)
                                    generic_jump_short(temp);
                                else
                                    generic_jump(temp);
                                sprintf(temp, INTERNAL_PREFIX "%d", label);
                                generic_label(temp);
                                generic_dump();
                            }
                            for (c = 0; c < name_size; c++) {
                                if ((c & 7) == 0) {
                                    if (target == CPU_9900) {
                                        fprintf(output, "\tbyte ");
                                    } else {
                                        fprintf(output, "\tDB ");
                                    }
                                }
                                if (target == CPU_9900) {
                                    fprintf(output, ">%02x", name[c] & 0xff);
                                } else {
                                    fprintf(output, "$%02x", name[c] & 0xff);
                                }
                                if ((c & 7) == 7 || c + 1 == name_size) {
                                    fprintf(output, "\n");
                                } else {
                                    fprintf(output, ",");
                                }
                            }

                            if (target == CPU_9900) {
                                fprintf(output, "\teven\n");
                                sprintf(temp, INTERNAL_PREFIX "%d", label2);
                                generic_label(temp);
                            }

                            if (target == CPU_Z80) {
                                sprintf(temp, INTERNAL_PREFIX "%d", label2);
                                generic_label(temp);
                            }
                        } else {
                            if (target == CPU_6502) {
                                if (cursor_value) {
                                    if (cursor_value == 2) {
                                        sprintf(temp, "#%d", cursor_pos & 0xff);
                                        cpu6502_1op("LDA", temp);
                                        sprintf(temp, "#%d", cursor_pos >> 8);
                                        cpu6502_1op("LDY", temp);
                                    }
                                    cpu6502_1op("STA", "cursor");
                                    cpu6502_1op("STY", "cursor+1");
                                }
                            }
                        }
                        get_lex();
                    } else if (lex == C_LESS || lex == C_NOTEQUAL) {
                        int format = 0;
                        int size = 1;
                        
                        if (target == CPU_6502) {
                            if (cursor_value) {
                                if (cursor_value == 2) {
                                    sprintf(temp, "#%d", cursor_pos & 0xff);
                                    cpu6502_1op("LDA", temp);
                                    sprintf(temp, "#%d", cursor_pos >> 8);
                                    cpu6502_1op("LDY", temp);
                                }
                                cpu6502_1op("STA", "cursor");
                                cpu6502_1op("STY", "cursor+1");
                            }
                        }
                        if (lex == C_NOTEQUAL) {    /* IntyBASIC compatibility */
                            get_lex();
                        } else {
                            get_lex();
                            if (lex == C_PERIOD) {
                                get_lex();
                                format = 1;
                                if (lex != C_NUM) {
                                    emit_error("missing size for number");
                                } else {
                                    size = value;
                                    get_lex();
                                }
                            } else if (lex == C_NUM) {
                                format = 2;
                                if (lex != C_NUM) {
                                    emit_error("missing size for number");
                                } else {
                                    size = value;
                                    get_lex();
                                }
                            }
                            if (lex == C_GREATER)
                                get_lex();
                            else
                                emit_error("missing > in PRINT for number");
                        }
                        if (size < 1)
                            size = 1;
                        if (size > 5)
                            size = 5;
                        module.print_number = 1;
                        module.print_char = 1;  /* Dependance */
                        type = evaluate_expression(1, TYPE_16, 0);
                        if (target == CPU_6502) {
                            if (format == 0) {
                                cpu6502_1op("JSR", "print_number");
                            } else if (format == 1) {
                                generic_interrupt_disable();
                                cpu6502_1op("LDX", "#2");
                                cpu6502_1op("STX", "temp");
                                cpu6502_1op("LDX", "#32");
                                cpu6502_1op("STX", "temp+1");
                                sprintf(temp, "print_number%d", size);
                                cpu6502_1op("JSR", temp);
                            } else if (format == 2) {
                                generic_interrupt_disable();
                                cpu6502_1op("LDX", "#2");
                                cpu6502_1op("STX", "temp");
                                cpu6502_1op("LDX", "#48");
                                cpu6502_1op("STX", "temp+1");
                                sprintf(temp, "print_number%d", size);
                                cpu6502_1op("JSR", temp);
                            }
                        } else if (target == CPU_9900) {
                            cpu9900_2op("mov", "r0", "r3");
                            if (format == 0) {
                                cpu9900_1op("bl", "@JSR");
                                cpu9900_1op("data", "print_number");
                            } else if (format == 1) {
                                generic_interrupt_disable();
                                cpu9900_2op("li", "r5", ">0220");
                                sprintf(temp, "print_number%d", size);
                                cpu9900_1op("bl", "@JSR");
                                cpu9900_1op("data", temp);
                            } else if (format == 2) {
                                generic_interrupt_disable();
                                cpu9900_2op("li", "r5", ">0230");
                                sprintf(temp, "print_number%d", size);
                                cpu9900_1op("bl", "@JSR");
                                cpu9900_1op("data", temp);
                            }
                        } else {
                            if (format == 0) {
                                cpuz80_1op("CALL", "print_number");
                            } else if (format == 1) {
                                generic_interrupt_disable();
                                cpuz80_2op("LD", "BC", "$0220");
                                sprintf(temp, "print_number%d", size);
                                cpuz80_1op("CALL", temp);
                            } else if (format == 2) {
                                generic_interrupt_disable();
                                cpuz80_2op("LD", "BC", "$0230");
                                sprintf(temp, "print_number%d", size);
                                cpuz80_1op("CALL", temp);
                            }
                        }
                    } else {
                        if (target == CPU_6502) {
                            if (cursor_value) {
                                if (cursor_value == 2) {
                                    sprintf(temp, "#%d", cursor_pos & 0xff);
                                    cpu6502_1op("LDA", temp);
                                    sprintf(temp, "#%d", cursor_pos >> 8);
                                    cpu6502_1op("LDY", temp);
                                }
                                cpu6502_1op("STA", "cursor");
                                cpu6502_1op("STY", "cursor+1");
                            }
                        }
                        if (lex == C_NAME && strcmp(name, "CHR$") == 0) {
                            get_lex();
                            if (lex != C_LPAREN)
                                emit_error("syntax error in CHR$");
                            else
                                get_lex();
                            type = evaluate_expression(1, TYPE_8, 0);
                            if (lex != C_RPAREN)
                                emit_error("syntax error in CHR$");
                            else
                                get_lex();
                            if (target == CPU_6502) {
                                cpu6502_noop("TAX");
                            } else if (target == CPU_9900) {
                                cpu9900_2op("mov", "r0", "r2");
                                cpu9900_1op("swpb", "r2");
                            }
                            module.print_char = 1;
                            generic_interrupt_disable();
                            generic_call("print_char");
                            generic_interrupt_enable();
                        } else {
                            module.print_number = 1;
                            module.print_char = 1;  /* Dependance */
                            type = evaluate_expression(1, TYPE_16, 0);
                            if (target == CPU_9900)
                                cpu9900_2op("mov", "r0", "r3");
                            generic_call("print_number");
                        }
                    }
                    cursor_value = 0;
                }
            } else if (strcmp(name, "DEFINE") == 0) {
                int pletter = 0;
                int vram_read = 0;
                
                get_lex();
                if (machine == NES) {
                    emit_error("DEFINE isn't implemented for NES");
                    break;
                }
                if (lex != C_NAME) {
                    emit_error("syntax error in DEFINE");
                } else if (strcmp(name, "SPRITE") == 0) {
                    get_lex();
                    if (lex == C_NAME && strcmp(name, "COLOR") == 0 && machine == MSX2) {
                        struct node *length;
                        struct node *source = NULL;
                        
                        get_lex();
                        type = evaluate_expression(1, TYPE_16, 0);  /* sprite number */
                        cpuz80_1op("PUSH", "HL");
                        if (lex == C_COMMA)
                            get_lex();
                        else
                            emit_error("missing comma in DEFINE");
                        length = evaluate_save_expression(1, TYPE_8);   /* count */
                        if (lex == C_COMMA)
                            get_lex();
                        else
                            emit_error("missing comma in DEFINE");
                        if (lex != C_NAME) {
                            emit_error("missing label in DEFINE");
                        } else if (strcmp(name, "VARPTR") == 0) {
                            source = evaluate_save_expression(1, TYPE_16);  /* CPU address (variable) */
                            node_generate(length, 0);
                            if ((source->regs & REG_A) != 0)
                                cpuz80_1op("PUSH", "AF");
                            node_generate(source, 0);
                            if ((source->regs & REG_A) != 0)
                                cpuz80_1op("POP", "AF");
                        } else {
                            node_generate(length, 0);   /* CPU address (immediate) */
                            strcpy(temp, LABEL_PREFIX);
                            strcat(temp, name);
                            cpuz80_2op("LD", "HL", temp);
                            get_lex();
                        }
                        generic_call("define_sprite_color");
                        node_delete(length);
                        node_delete(source);
                    } else {
                        if (lex == C_NAME && strcmp(name, "PLETTER") == 0) {
                            pletter = 1;
                            get_lex();
                        }
                        if (pletter) {
                            type = evaluate_expression(1, TYPE_16, 0);
                            if (target == CPU_6502) {
                                cpu6502_1op("ASL", "A");
                                cpu6502_1op("ASL", "A");
                                cpu6502_1op("LDY", "#7");
                                cpu6502_1op("STY", "pointer+1");
                                cpu6502_1op("ASL", "A");
                                cpu6502_1op("ROL", "pointer+1");
                                cpu6502_1op("ASL", "A");
                                cpu6502_1op("ROL", "pointer+1");
                                cpu6502_1op("ASL", "A");
                                cpu6502_1op("ROL", "pointer+1");
                                cpu6502_1op("STA", "pointer");
                            } else if (target == CPU_9900) {
                                cpu9900_2op("mov","r0","r4");
                                cpu9900_2op("sla","r4","5");
                                cpu9900_2op("ai","r4",">3800");
                            } else {
                                cpuz80_2op("ADD", "HL", "HL");
                                cpuz80_2op("ADD", "HL", "HL");
                                if (machine == SMS)
                                    cpuz80_2op("SET", "1", "H");
                                else
                                    cpuz80_2op("LD", "H", "$07");
                                cpuz80_2op("ADD", "HL", "HL");
                                cpuz80_2op("ADD", "HL", "HL");
                                cpuz80_2op("ADD", "HL", "HL");
                                if (machine == SMS)
                                    cpuz80_2op("ADD", "HL", "HL");
                                cpuz80_2op("EX", "DE", "HL");
                            }
                            if (lex == C_COMMA)
                                get_lex();
                            else
                                emit_error("missing comma in DEFINE");
                            type = evaluate_expression(2, TYPE_8, 0);
                            if (lex == C_COMMA)
                                get_lex();
                            else
                                emit_error("missing comma in DEFINE");
                            if (lex != C_NAME) {
                                emit_error("missing label in DEFINE");
                            } else {
                                if (target == CPU_6502) {
                                    strcpy(temp, "#" LABEL_PREFIX);
                                    strcat(temp, name);
                                    cpu6502_1op("LDA", temp);
                                    strcat(temp, ">>8");
                                    cpu6502_1op("LDY", temp);
                                    cpu6502_1op("STA", "temp");
                                    cpu6502_1op("STY", "temp+1");
                                } else if (target == CPU_9900) {
                                    strcpy(temp, LABEL_PREFIX);
                                    strcat(temp, name);
                                    cpu9900_2op("li", "r2", temp);
                                    cpu9900_2op("mov","r4","r1");
                                } else {
                                    strcpy(temp, LABEL_PREFIX);
                                    strcat(temp, name);
                                    cpuz80_2op("LD", "HL", temp);
                                }
                                get_lex();
                            }
                            generic_call("unpack");
                            compression_used = 1;
                        } else {
                            struct node *length;
                            struct node *source = NULL;
                            
                            type = evaluate_expression(1, TYPE_16, 0);  /* sprite number */
                            if (target == CPU_6502) {
                                cpu6502_1op("STA", "pointer");
                            } else if (target == CPU_9900) {
                                cpu9900_2op("mov","r0","r4");
                            } else {
                                cpuz80_1op("PUSH", "HL");
                            }
                            if (lex == C_COMMA)
                                get_lex();
                            else
                                emit_error("missing comma in DEFINE");
                            length = evaluate_save_expression(1, TYPE_8);   /* count */
                            if (lex == C_COMMA)
                                get_lex();
                            else
                                emit_error("missing comma in DEFINE");
                            if (lex != C_NAME) {
                                emit_error("missing label in DEFINE");
                            } else if (strcmp(name, "VARPTR") == 0) {
                                source = evaluate_save_expression(1, TYPE_16);  /* CPU address (variable) */
                                node_generate(length, 0);
                                if (target == CPU_6502) {
                                    cpu6502_noop("PHA");
                                    node_generate(source, 0);
                                    cpu6502_1op("STA", "temp");
                                    cpu6502_1op("STY", "temp+1");
                                    cpu6502_noop("PLA");
                                } else if (target == CPU_9900) {
                                    cpu9900_2op("mov","r0","r5");
                                    node_generate(source, 0);
                                } else {
                                    if ((source->regs & REG_A) != 0)
                                        cpuz80_1op("PUSH", "AF");
                                    node_generate(source, 0);
                                    if ((source->regs & REG_A) != 0)
                                        cpuz80_1op("POP", "AF");
                                }
                            } else {
                                node_generate(length, 0);   /* CPU address (immediate) */
                                if (target == CPU_6502) {
                                    cpu6502_noop("PHA");
                                    strcpy(temp, "#" LABEL_PREFIX);
                                    strcat(temp, name);
                                    cpu6502_1op("LDA", temp);
                                    cpu6502_1op("STA", "temp");
                                    strcat(temp, ">>8");
                                    cpu6502_1op("LDA", temp);
                                    cpu6502_1op("STA", "temp+1");
                                    cpu6502_noop("PLA");
                                } else if (target == CPU_9900) {
                                    cpu9900_2op("mov","r0","r5");
                                    strcpy(temp, LABEL_PREFIX);
                                    strcat(temp, name);
                                    cpu9900_2op("li","r0",temp);
                                } else {
                                    strcpy(temp, LABEL_PREFIX);
                                    strcat(temp, name);
                                    cpuz80_2op("LD", "HL", temp);
                                }
                                get_lex();
                            }
                            module.define_sprite = 1;
                            generic_call("define_sprite");
                            node_delete(length);
                            node_delete(source);
                        }
                    }
                } else if (strcmp(name, "CHAR") == 0 || strcmp(name, "COLOR") == 0) {
                    int color;
                    struct node *length;
                    struct node *source = NULL;
                    
                    if (strcmp(name, "COLOR") == 0)
                        color = 1;
                    else
                        color = 0;
                    get_lex();
                    if (lex == C_NAME && strcmp(name, "PLETTER") == 0) {
                        pletter = 1;
                        get_lex();
                    }
                    type = evaluate_expression(1, TYPE_16, 0);
                    if (target == CPU_6502) {
                        cpu6502_1op("STA", "pointer");
                    } else if (target == CPU_9900) {
                        /* char in r4, data in r0, count in r5 */
                        cpu9900_2op("mov","r0","r4");
                    } else {
                        cpuz80_1op("PUSH", "HL");
                    }
                    if (lex == C_COMMA)
                        get_lex();
                    else
                        emit_error("missing comma in DEFINE");
                    length = evaluate_save_expression(1, TYPE_8);
                    if (lex == C_COMMA)
                        get_lex();
                    else
                        emit_error("missing comma in DEFINE");
                    if (lex != C_NAME) {
                        emit_error("missing label in DEFINE");
                    } else if (!pletter && strcmp(name, "VARPTR") == 0) {
                        source = evaluate_save_expression(1, TYPE_16);
                        node_generate(length, 0);
                        if (target == CPU_6502) {
                            cpu6502_noop("PHA");
                            node_generate(source, 0);
                            cpu6502_1op("STA", "temp");
                            cpu6502_1op("STY", "temp+1");
                            cpu6502_noop("PLA");
                        } else if (target == CPU_9900) {
                            /* char in r4, data in r0, count in r5 */
                            cpu9900_2op("mov","r0","r5");
                            node_generate(source, 0);
                        } else {
                            if ((source->regs & REG_A) != 0)
                                cpuz80_1op("PUSH", "AF");
                            node_generate(source, 0);
                            if ((source->regs & REG_A) != 0)
                                cpuz80_1op("POP", "AF");
                        }
                    } else {
                        node_generate(length, 0);
                        if (target == CPU_6502) {
                            cpu6502_noop("PHA");
                            strcpy(temp, "#" LABEL_PREFIX);
                            strcat(temp, name);
                            cpu6502_1op("LDA", temp);
                            cpu6502_1op("STA", "temp");
                            strcat(temp, ">>8");
                            cpu6502_1op("LDA", temp);
                            cpu6502_1op("STA", "temp+1");
                            cpu6502_noop("PLA");
                        } else if (target == CPU_9900) {
                            /* char in r4, data in r0, count in r5 */
                            cpu9900_2op("mov","r0","r5");
                            strcpy(temp, LABEL_PREFIX);
                            strcat(temp, name);
                            cpu9900_2op("li","r0",temp);
                        } else {
                            strcpy(temp, LABEL_PREFIX);
                            strcat(temp, name);
                            cpuz80_2op("LD", "HL", temp);
                        }
                        get_lex();
                    }
                    if (pletter) {
                        generic_call(color ? "define_color_unpack" : "define_char_unpack");
                        compression_used = 1;
                    } else {
                        if (color)
                            module.define_color = 1;
                        else
                            module.define_char = 1;
                        generic_call(color ? "define_color" : "define_char");
                    }
                    node_delete(length);
                    node_delete(source);
                } else if (strcmp(name, "VRAM") == 0) {
                    struct node *source;
                    struct node *target2;
                    struct node *length;
                    
                    get_lex();
                    if (lex == C_NAME && strcmp(name, "PLETTER") == 0) {
                        pletter = 1;
                        get_lex();
                    } else if (lex == C_NAME && strcmp(name, "READ") == 0) {
                        vram_read = 1;
                        get_lex();
                    }
                    target2 = evaluate_save_expression(1, TYPE_16);
                    if (lex == C_COMMA)
                        get_lex();
                    else
                        emit_error("missing comma in DEFINE");
                    length = evaluate_save_expression(1, TYPE_16);
                    if (lex == C_COMMA)
                        get_lex();
                    else
                        emit_error("missing comma in DEFINE");
                    if (lex != C_NAME) {
                        emit_error("missing label in DEFINE");
                        source = NULL;
                    } else if (!pletter && strcmp(name, "VARPTR") == 0) {
                        source = evaluate_save_expression(1, TYPE_16);
                        if (target == CPU_6502) {
                            node_generate(target2, 0);
                            cpu6502_1op("STA", "pointer");
                            cpu6502_1op("STY", "pointer+1");
                            node_generate(length, 0);
                            cpu6502_noop("PHA");
                            cpu6502_noop("TYA");
                            cpu6502_noop("PHA");
                            node_generate(source, 0);
                            cpu6502_1op("STA", "temp");
                            cpu6502_1op("STY", "temp+1");
                            cpu6502_noop("PLA");
                            cpu6502_1op("STA", "temp2+1");
                            cpu6502_noop("PLA");
                            cpu6502_1op("STA", "temp2");
                        } else if (target == CPU_9900) {
                            node_generate(target2, 0);
                            cpu9900_2op("mov","r0","r4");   /* save it off, cause we need it at the end in r0 */
                            node_generate(length, 0);
                            cpu9900_2op("mov","r0","r5");
                            node_generate(source, 0);
                        } else {
                            node_generate(length, 0);
                            if (((target2->regs | source->regs) & REG_BC) == 0) {
                                cpuz80_2op("LD", "B", "H");
                                cpuz80_2op("LD", "C", "L");
                            } else {
                                cpuz80_1op("PUSH", "HL");
                            }
                            node_generate(target2, 0);
                            if ((source->regs & REG_DE) == 0) {
                                cpuz80_2op("EX", "DE", "HL");
                                node_generate(source, 0);
                            } else {
                                cpuz80_1op("PUSH", "HL");
                                node_generate(source, 0);
                                cpuz80_1op("POP", "DE");
                            }
                            if (((target2->regs | source->regs) & REG_BC) != 0)
                                cpuz80_1op("POP", "BC");
                        }
                    } else {
                        source = NULL;
                        if (target == CPU_6502) {
                            if (!pletter) {
                                node_generate(length, 0);
                                cpu6502_noop("PHA");
                                cpu6502_noop("TYA");
                                cpu6502_noop("PHA");
                            }
                        } else if (target == CPU_9900) {
                            if (!pletter) {
                                node_generate(length, 0);
                                cpu9900_2op("mov","r0","r5");
                            }
                        } else {
                            if (!pletter) {
                                node_generate(length, 0);
                                if ((target2->regs & REG_BC) == 0) {
                                    cpuz80_2op("LD", "B", "H");
                                    cpuz80_2op("LD", "C", "L");
                                } else {
                                    cpuz80_1op("PUSH", "HL");
                                }
                            }
                        }
                        node_generate(target2, 0);
                        if (target == CPU_6502) {
                            cpu6502_1op("STA", "pointer");
                            cpu6502_1op("STY", "pointer+1");
                            strcpy(temp, "#" LABEL_PREFIX);
                            strcat(temp, name);
                            cpu6502_1op("LDA", temp);
                            strcat(temp, ">>8");
                            cpu6502_1op("LDY", temp);
                            cpu6502_1op("STA", "temp");
                            cpu6502_1op("STY", "temp+1");
                            if (!pletter) {
                                cpu6502_noop("PLA");
                                cpu6502_1op("STA", "temp2+1");
                                cpu6502_noop("PLA");
                                cpu6502_1op("STA", "temp2");
                            }
                        } else if (target == CPU_9900) {
                            cpu9900_2op("mov","r0","r4");
                            strcpy(temp, LABEL_PREFIX);
                            strcat(temp, name);
                            cpu9900_2op("li","r0",temp);
                        } else {
                            cpuz80_2op("EX", "DE", "HL");
                            strcpy(temp, LABEL_PREFIX);
                            strcat(temp, name);
                            cpuz80_2op("LD", "HL", temp);
                            if (!pletter) {
                                if ((target2->regs & REG_BC) != 0)
                                    cpuz80_1op("POP", "BC");
                            }
                        }
                        get_lex();
                    }
                    if (pletter) {
                        if (target == CPU_9900) {
                            cpu9900_2op("mov","r0","r2");
                            cpu9900_2op("mov","r4","r1");
                        }
                        generic_call("unpack");
                        compression_used = 1;
                    } else {
                        if (target == CPU_9900) {
                            cpu9900_2op("mov","r0","r2");
                            cpu9900_2op("mov","r5","r3");
                            cpu9900_2op("mov","r4","r0");
                        }
                        generic_interrupt_disable();
                        if (vram_read) {
                            generic_call("LDIRMV");
                        } else {
                            generic_call("LDIRVM");
                        }
                        generic_interrupt_enable();
                    }
                    node_delete(length);
                    node_delete(target2);
                    node_delete(source);
                } else {
                    emit_error("syntax error in DEFINE");
                }
            } else if (strcmp(name, "SPRITE") == 0) {
                get_lex();
                if (lex == C_NAME && strcmp(name, "FLICKER") == 0) {
                    get_lex();
                    if (lex == C_NAME && strcmp(name, "ON") == 0) {
                        if (target == CPU_6502) {
                            cpu6502_1op("LDA", "mode");
                            cpu6502_1op("AND", "#251");
                            cpu6502_1op("STA", "mode");
                        } else if (target == CPU_9900) {
                            cpu9900_2op("li", "r0", ">0400");
                            cpu9900_2op("szcb", "r0", "@mode");
                        } else {
                            cpuz80_2op("LD", "HL", "mode");
                            cpuz80_2op("RES", "2", "(HL)");
                        }
                        get_lex();
                    } else if (lex == C_NAME && strcmp(name, "OFF") == 0) {
                        if (target == CPU_6502) {
                            cpu6502_1op("LDA", "mode");
                            cpu6502_1op("ORA", "#4");
                            cpu6502_1op("STA", "mode");
                        } else if (target == CPU_9900) {
                            cpu9900_2op("li", "r0", ">0400");
                            cpu9900_2op("socb", "r0", "@mode");
                        } else {
                            cpuz80_2op("LD", "HL", "mode");
                            cpuz80_2op("SET", "2", "(HL)");
                        }
                        get_lex();
                    } else {
                        emit_error("only allowed SPRITE FLICKER ON/OFF");
                    }
                } else {
                    type = evaluate_expression(1, TYPE_8, 0);
                    if (target == CPU_6502)
                        cpu6502_noop("PHA");
                    else if (target == CPU_9900)
                        cpu9900_2op("mov","r0","r4");
                    else
                        cpuz80_1op("PUSH", "AF");
                    if (lex == C_COMMA)
                        get_lex();
                    else
                        emit_error("missing comma in SPRITE");
                    type = evaluate_expression(1, TYPE_8, 0);
                    if (target == CPU_6502)
                        cpu6502_1op("STA", "sprite_data");
                    else if (target == CPU_9900)
                        cpu9900_2op("movb","r0","r5");
                    else
                        cpuz80_1op("PUSH", "AF");
                    if (lex == C_COMMA)
                        get_lex();
                    else
                        emit_error("missing comma in SPRITE");
                    type = evaluate_expression(1, TYPE_8, 0);
                    if (target == CPU_6502) {
                        if (machine == NES)
                            cpu6502_1op("STA", "sprite_data+3");
                        else
                            cpu6502_1op("STA", "sprite_data+1");
                    } else if (target == CPU_9900) {
                        cpu9900_2op("movb","r0","r6");
                    } else {
                        cpuz80_1op("PUSH", "AF");
                    }
                    if (lex == C_COMMA)
                        get_lex();
                    else
                        emit_error("missing comma in SPRITE");
                    type = evaluate_expression(1, TYPE_8, 0);
                    if (machine == MSX2 && lex != C_COMMA) {
                        generic_call("update_sprite2");
                    } else {
                        if (machine != SMS) {
                            if (target == CPU_6502) {
                                if (machine == NES)
                                    cpu6502_1op("STA", "sprite_data+1");
                                else
                                    cpu6502_1op("STA", "sprite_data+2");
                            } else if (target == CPU_9900)
                                cpu9900_2op("movb","r0","r7");
                            else
                                cpuz80_1op("PUSH", "AF");
                            if (lex == C_COMMA)
                                get_lex();
                            else
                                emit_error("missing comma in SPRITE");
                            type = evaluate_expression(1, TYPE_8, 0);
                            if (target == CPU_6502) {
                                if (machine == NES)
                                    cpu6502_1op("STA", "sprite_data+2");
                                else
                                    cpu6502_1op("STA", "sprite_data+3");
                                cpu6502_noop("PLA");
                            }
                        }
                        module.update_sprite = 1;
                        generic_call("update_sprite");
                    }
                }
            } else if (strcmp(name, "BITMAP") == 0) {
                generic_dump();
                get_lex();
                if (lex != C_STRING ) {
                    emit_error("syntax error in BITMAP");
                } else if (name_size == 16) {   /* 16x16 sprites */
                    int c;
                    
                    if (machine == NES) {
                        int first_time = 1;
                        
                        for (c = 0; c < 16; c++) {
                            if (name[c] != 0x30 && name[c] != 0x5f   /* 0 and _ */
                                && name[c] != 0x20 && name[c] != 0x2e) {  /* space and . */
                                int d;
                                
                                if (name[c] >= '0' && name[c] <= '3') {
                                    d = name[c] - 0x30;
                                } else {
                                    if (first_time) {
                                        emit_warning("only 0-3 can be used in BITMAP");
                                        first_time = 0;
                                    }
                                    d = 0;
                                }
                                if (c < 8) {
                                    value |= ((d & 1) << 7) >> c;
                                    value |= ((d & 2) << 6) >> c << 8;
                                } else {
                                    value |= ((d & 1) << 7) >> (c & 7) << 16;
                                    value |= ((d & 2) << 6) >> (c & 7) << 24;
                                }
                            }
                        }
                        get_lex();
                        if (current_chrrom == -1) {
                            emit_error("BITMAP used without choosing CHRROM table");
                        } else if (chrrom_pointer + 48 >= CHRROM_PAGE) {
                            emit_error("More than 512 patterns");
                        } else {
                            c = current_chrrom * CHRROM_PAGE + chrrom_pointer;
                            chrrom_data[c] = value;
                            chrrom_data[c + 8] = value >> 8;
                            chrrom_data[c + 32] = value >> 16;
                            chrrom_data[c + 40] = value >> 24;
                            chrrom_pointer++;
                            if ((chrrom_pointer & 7) == 0)
                                chrrom_pointer += 8;
                            if ((chrrom_pointer & 31) == 0)
                                chrrom_pointer += 32;
                        }
                    } else if (machine == SMS) {
                        int first_time = 1;
                        
                        value = 0;
                        for (c = 0; c < 8; c++) {
                            if (name[c] != 0x30 && name[c] != 0x5f   /* 0 and _ */
                                && name[c] != 0x20 && name[c] != 0x2e) {  /* space and . */
                                int d;
                                
                                if (isxdigit(name[c])) {
                                    d = toupper(name[c]) - 0x30;
                                    if (d > 9)
                                        d -= 7;
                                } else {
                                    if (first_time) {
                                        emit_warning("invalid hexadecimal value in BITMAP");
                                        first_time = 0;
                                    }
                                    d = 0;
                                }
                                value |= ((d & 1) << 7) >> c;
                                value |= ((d & 2) << 6) >> c << 8;
                                value |= ((d & 4) << 5) >> c << 16;
                                value |= ((d & 8) << 4) >> c << 24;
                            }
                        }
                        bitmap[bitmap_byte + 0] = value;
                        bitmap[bitmap_byte + 1] = value >> 8;
                        bitmap[bitmap_byte + 2] = value >> 16;
                        bitmap[bitmap_byte + 3] = value >> 24;
                        value = 0;
                        for (c = 0; c < 8; c++) {
                            if (name[8 + c] != 0x30 && name[8 + c] != 0x5f   /* 0 and _ */
                                && name[8 + c] != 0x20 && name[8 + c] != 0x2e) {  /* space and . */
                                int d;
                                
                                if (isxdigit(name[8 + c])) {
                                    d = toupper(name[8 + c]) - 0x30;
                                    if (d > 9)
                                        d -= 7;
                                } else {
                                    if (first_time) {
                                        emit_warning("invalid hexadecimal value in BITMAP");
                                        first_time = 0;
                                    }
                                    d = 0;
                                }
                                value |= ((d & 1) << 7) >> c;
                                value |= ((d & 2) << 6) >> c << 8;
                                value |= ((d & 4) << 5) >> c << 16;
                                value |= ((d & 8) << 4) >> c << 24;
                            }
                        }
                        get_lex();
                        bitmap[bitmap_byte + 64] = value;
                        bitmap[bitmap_byte + 65] = value >> 8;
                        bitmap[bitmap_byte + 66] = value >> 16;
                        bitmap[bitmap_byte + 67] = value >> 24;
                        bitmap_byte += 4;
                        if (bitmap_byte == 64) {
                            bitmap_byte = 0;
                            for (c = 0; c < 128; c += 8) {
                                sprintf(temp, "\tDB $%02x,$%02x,$%02x,$%02x,$%02x,$%02x,$%02x,$%02x\n",
                                        bitmap[c], bitmap[c + 1], bitmap[c + 2], bitmap[c + 3],
                                        bitmap[c + 4], bitmap[c + 5], bitmap[c + 6], bitmap[c + 7]);
                                fprintf(output, "%s", temp);
                            }
                        }
                    } else {
                        value = 0;
                        for (c = 0; c < 16; c++) {
                            if (name[c] != 0x30 && name[c] != 0x5f   /* 0 and _ */
                                && name[c] != 0x20 && name[c] != 0x2e)  /* space and . */
                                value |= 0x8000 >> c;
                        }
                        get_lex();
                        bitmap[bitmap_byte] = value >> 8;
                        bitmap[bitmap_byte + 16] = value;
                        bitmap_byte++;
                        if (bitmap_byte >= 16) {
                            bitmap_byte = 0;
                            for (c = 0; c < 32; c += 8) {
                                if (target == CPU_9900) {
                                    sprintf(temp, "\tbyte >%02x,>%02x,>%02x,>%02x,>%02x,>%02x,>%02x,>%02x\n",
                                            bitmap[c], bitmap[c + 1], bitmap[c + 2], bitmap[c + 3],
                                            bitmap[c + 4], bitmap[c + 5], bitmap[c + 6], bitmap[c + 7]);
                                } else {
                                    sprintf(temp, "\tDB $%02x,$%02x,$%02x,$%02x,$%02x,$%02x,$%02x,$%02x\n",
                                            bitmap[c], bitmap[c + 1], bitmap[c + 2], bitmap[c + 3],
                                            bitmap[c + 4], bitmap[c + 5], bitmap[c + 6], bitmap[c + 7]);
                                }
                                fprintf(output, "%s", temp);
                            }
                        }
                    }
                } else if (name_size == 8) {
                    int c;
                    
                    value = 0;
                    if (machine == NES) {
                        int first_time = 1;
                        
                        for (c = 0; c < 8; c++) {
                            if (name[c] != 0x30 && name[c] != 0x5f   /* 0 and _ */
                                && name[c] != 0x20 && name[c] != 0x2e) {  /* space and . */
                                int d;
                                
                                if (name[c] >= '0' && name[c] <= '3') {
                                    d = name[c] - 0x30;
                                } else {
                                    if (first_time) {
                                        emit_warning("only 0-3 can be used in BITMAP");
                                        first_time = 0;
                                    }
                                    d = 0;
                                }
                                value |= ((d & 1) << 7) >> c;
                                value |= ((d & 2) << 6) >> c << 8;
                            }
                        }
                        get_lex();
                        if (current_chrrom == -1) {
                            emit_error("BITMAP used without choosing CHRROM table");
                        } else if (chrrom_pointer == 8192) {
                            emit_error("More than 512 patterns");
                        } else {
                            chrrom_data[current_chrrom * CHRROM_PAGE + chrrom_pointer] = value;
                            chrrom_data[current_chrrom * CHRROM_PAGE + chrrom_pointer + 8] = value >> 8;
                            chrrom_pointer++;
                            if ((chrrom_pointer & 7) == 0)
                                chrrom_pointer += 8;
                        }
                    } else if (machine == SMS) {
                        int first_time = 1;
                        
                        for (c = 0; c < 8; c++) {
                            if (name[c] != 0x30 && name[c] != 0x5f   /* 0 and _ */
                                && name[c] != 0x20 && name[c] != 0x2e) {  /* space and . */
                                int d;

                                if (isxdigit(name[c])) {
                                    d = toupper(name[c]) - 0x30;
                                    if (d > 9)
                                        d -= 7;
                                } else {
                                    if (first_time) {
                                        emit_warning("invalid hexadecimal value in BITMAP");
                                        first_time = 0;
                                    }
                                    d = 0;
                                }
                                value |= ((d & 1) << 7) >> c;
                                value |= ((d & 2) << 6) >> c << 8;
                                value |= ((d & 4) << 5) >> c << 16;
                                value |= ((d & 8) << 4) >> c << 24;
                            }
                        }
                        get_lex();
                        bitmap[bitmap_byte++] = value;
                        bitmap[bitmap_byte++] = value >> 8;
                        bitmap[bitmap_byte++] = value >> 16;
                        bitmap[bitmap_byte++] = value >> 24;
                    } else {
                        for (c = 0; c < 8; c++) {
                            if (name[c] != 0x30 && name[c] != 0x5f   /* 0 and _ */
                                && name[c] != 0x20 && name[c] != 0x2e)  /* space and . */
                                value |= 0x80 >> c;
                        }
                        get_lex();
                        bitmap[bitmap_byte] = value;
                        bitmap_byte++;
                    }
                    if (bitmap_byte >= 8) {
                        bitmap_byte = 0;
                        c = 0;
                        if (target == CPU_9900) {
                            sprintf(temp, "\tbyte >%02x,>%02x,>%02x,>%02x,>%02x,>%02x,>%02x,>%02x\n",
                                    bitmap[c], bitmap[c + 1], bitmap[c + 2], bitmap[c + 3],
                                    bitmap[c + 4], bitmap[c + 5], bitmap[c + 6], bitmap[c + 7]);
                        } else {
                            sprintf(temp, "\tDB $%02x,$%02x,$%02x,$%02x,$%02x,$%02x,$%02x,$%02x\n",
                                    bitmap[c], bitmap[c + 1], bitmap[c + 2], bitmap[c + 3],
                                    bitmap[c + 4], bitmap[c + 5], bitmap[c + 6], bitmap[c + 7]);
                        }
                        fprintf(output, "%s", temp);
                    }
                } else {
                    emit_error("width error in BITMAP");
                }
            } else if (strcmp(name, "BORDER") == 0) {
                int type;
                
                get_lex();
                if (lex != C_COMMA) {
                    type = evaluate_expression(1, TYPE_8, 0);
                    if (target == CPU_6502) {
                        if (machine == NES) {
                            emit_warning("BORDER first argument ignored for NES/Famicom (use PALETTE 0)");
                        } else {
                            cpu6502_1op("LDX", "#7");
                            generic_interrupt_disable();
                            cpu6502_1op("JSR", "WRTVDP");
                        }
                    } else if (target == CPU_9900) {
                        /* this is just a lot faster inline than jumping through hoops... */
                        cpu9900_2op("srl","r0","8");
                        cpu9900_2op("ori","r0",">8700");
                        cpu9900_1op("swpb","r0");
                        generic_interrupt_disable();
                        cpu9900_2op("movb","r0","@VDPWADR");
                        cpu9900_1op("swpb","r0");
                        cpu9900_2op("movb","r0","@VDPWADR");
                    } else {
                        cpuz80_2op("LD", "B", "A");
                        cpuz80_2op("LD", "C", "7");
                        generic_interrupt_disable();
                        cpuz80_1op("CALL", "WRTVDP");
                    }
                    generic_interrupt_enable();
                }
                if (lex == C_COMMA) {
                    get_lex();
                    type = evaluate_expression(1, TYPE_8, 0);
                    if (machine != SMS && machine != NES && machine != MSX2) {
                        emit_error("The 2nd BORDER argument only available for MSX2/SMS/NES/Famicom");
                    } else if (machine == SMS) {
                        cpuz80_1op("AND", "$07");
                        cpuz80_1op("OR", "$20");
                        cpuz80_noop("RRCA");
                        cpuz80_noop("RRCA");
                        cpuz80_noop("RRCA");
                        cpuz80_2op("LD", "B", "A");
                        cpuz80_2op("LD", "C", "0");
                        generic_interrupt_disable();
                        cpuz80_1op("CALL", "WRTVDP");
                        generic_interrupt_enable();
                    } else if (machine == MSX2) {
                        cpuz80_1op("AND", "$03");
                        cpuz80_2op("LD", "B", "A");
                        cpuz80_2op("LD", "C", "25");
                        generic_interrupt_disable();
                        cpuz80_1op("CALL", "WRTVDP");
                        generic_interrupt_enable();
                    } else if (machine == NES) {
                        cpu6502_1op("ASL", "A");
                        cpu6502_1op("AND", "#$06");
                        cpu6502_noop("PHA");
                        cpu6502_1op("LDA", "ppu_mask");
                        cpu6502_1op("AND", "#$f9");
                        cpu6502_1op("STA", "ppu_mask");
                        cpu6502_noop("PLA");
                        cpu6502_1op("ORA", "ppu_mask");
                        cpu6502_1op("STA", "ppu_mask");
                    }
                }
            } else if (strcmp(name, "SCROLL") == 0) {   /* Sega Master System / MSX2 / NES/Famicom */
                int type;
                
                get_lex();
                if (machine != SMS && machine != NES && machine != MSX2)
                    emit_error("SCROLL is only available for MSX2/SMS/NES/Famicom");
                if (lex != C_COMMA) {
                    if (machine == SMS) {
                        type = evaluate_expression(1, TYPE_8, 0);
                        cpuz80_2op("LD", "B", "A");
                        cpuz80_2op("LD", "C", "8");
                        generic_interrupt_disable();
                        cpuz80_1op("CALL", "WRTVDP");
                        generic_interrupt_enable();
                    } else if (machine == MSX2) {
                        type = evaluate_expression(1, TYPE_16, 0);
                        cpuz80_2op("LD", "A", "L");
                        cpuz80_1op("AND", "7");
                        cpuz80_2op("LD", "B", "A");
                        cpuz80_2op("LD", "C", "27");
                        generic_interrupt_disable();
                        cpuz80_1op("CALL", "WRTVDP");
                        cpuz80_2op("LD", "A", "L");
                        cpuz80_1op("SRL", "H");
                        cpuz80_noop("RRA");
                        cpuz80_noop("RRA");
                        cpuz80_noop("RRA");
                        cpuz80_1op("AND", "63");
                        cpuz80_2op("LD", "B", "A");
                        cpuz80_2op("LD", "C", "26");
                        cpuz80_1op("CALL", "WRTVDP");
                        generic_interrupt_enable();
                    } else {
                        type = evaluate_expression(1, TYPE_16, 0);
                        cpu6502_1op("STA", "scroll_x");
                        cpu6502_1op("STY", "scroll_x+1");
                    }
                }
                if (lex == C_COMMA) {
                    get_lex();
                    if (machine == SMS) {
                        type = evaluate_expression(1, TYPE_8, 0);
                        cpuz80_2op("LD", "B", "A");
                        cpuz80_2op("LD", "C", "9");
                        generic_interrupt_disable();
                        cpuz80_1op("CALL", "WRTVDP");
                        generic_interrupt_enable();
                    } else if (machine == MSX2) {
                        type = evaluate_expression(1, TYPE_8, 0);
                        cpuz80_2op("LD", "B", "A");
                        cpuz80_2op("LD", "C", "23");
                        generic_interrupt_disable();
                        cpuz80_1op("CALL", "WRTVDP");
                        generic_interrupt_enable();
                    } else {
                        type = evaluate_expression(1, TYPE_16, 0);
                        cpu6502_1op("STA", "scroll_y");
                        cpu6502_1op("STY", "scroll_y+1");
                    }
                }
            } else if (strcmp(name, "PALETTE") == 0) {  /* Sega Master System / NES / MSX2 */
                int type;
                struct node *source;
                
                get_lex();
                if (machine != SMS && machine != NES && machine != MSX && machine != MSX2)
                    emit_error("PALETTE is only available on SMS/GG/NES/Famicom/MSX/MSX2");
                if (lex == C_NAME && strcmp(name, "LOAD") == 0) {
                    get_lex();
                    if (lex != C_NAME) {
                        emit_error("missing label in PALETTE LOAD");
                    } else if (strcmp(name, "VARPTR") == 0) {
                        source = evaluate_save_expression(1, TYPE_16);  /* CPU address (variable) */
                        node_generate(source, 0);
                        node_delete(source);
                    } else {
                        if (machine == SMS || machine == MSX2 || machine == MSX) {
                            strcpy(temp, LABEL_PREFIX);
                            strcat(temp, name);
                            cpuz80_2op("LD", "HL", temp);
                            generic_call("palette_load");
                        } else if (machine == NES) {
                            cpu6502_1op("LDA", "#0");
                            cpu6502_1op("STA", "pointer");
                            cpu6502_1op("LDA", "#63");
                            cpu6502_1op("STA", "pointer+1");
                            cpu6502_1op("LDA", "#32");
                            cpu6502_1op("STA", "temp2");
                            strcpy(temp, "#" LABEL_PREFIX);
                            strcat(temp, name);
                            cpu6502_1op("LDA", temp);
                            cpu6502_1op("STA", "temp");
                            strcat(temp, ">>8");
                            cpu6502_1op("LDA", temp);
                            cpu6502_1op("STA", "temp+1");
                            cpu6502_1op("JSR", "LDIRVM");
                        }
                        get_lex();
                    }
                } else if (lex == C_NAME && strcmp(name, "DEFAULT") == 0) {
                    get_lex();
                    if (machine != MSX2 && machine != SMS && machine != MSX)
                        emit_error("PALETTE DEFAULT is only available in MSX2/SMS/GG");
                    generic_call("palette_default");
                } else {
                    type = evaluate_expression(1, TYPE_8, 0);
                    if (machine == SMS) {
                        generic_interrupt_disable();
                        if (game_gear == 1) /* Palette entries are 2 bytes */
                            cpuz80_2op("ADD", "A", "A");
                        cpuz80_2op("LD", "L", "A");
                        cpuz80_2op("LD", "H", "$C0");
                        cpuz80_1op("CALL", "SETWRT");
                    } else if (machine == NES) {
                        cpu6502_1op("LDX", "ppu_pointer");
                        cpu6502_1op("STA", "PPUBUF,X");
                        cpu6502_1op("LDA", "#$7f");
                        cpu6502_1op("STA", "PPUBUF+1,X");
                    } else if (machine == MSX2 || machine == MSX) {
                        generic_interrupt_disable();
                        cpuz80_2op("LD", "B", "A");
                        cpuz80_2op("LD", "C", "$10");
                        if (machine == MSX) {
                            cpuz80_2op("LD", "A", "($002d)");
                            cpuz80_1op("OR", "A");  /* Detect MSX1 and jump to avoid */
                            cpuz80_2op("JR", "Z", "$+5");
                        }
                        cpuz80_1op("CALL", "WRTVDP");
                    }
                    if (lex != C_COMMA)
                        emit_error("missing comma in PALETTE");
                    else
                        get_lex();
                    type = evaluate_expression(1, ((machine == MSX2 || machine == MSX || (machine == SMS && game_gear != 0)) ? TYPE_16 : TYPE_8), 0);
                    if (machine == SMS) {
                        if (game_gear) {
                            cpuz80_2op("LD", "A", "L");
                            cpuz80_2op("OUT", "(VDP)", "A");
                            cpuz80_2op("LD", "A", "H");
                            cpuz80_2op("OUT", "(VDP)", "A");
                        } else {
                            cpuz80_2op("OUT", "(VDP)", "A");
                        }
                        generic_interrupt_enable();
                    } else if (machine == NES) {
                        cpu6502_1op("LDX", "ppu_pointer");
                        cpu6502_1op("STA", "PPUBUF+2,X");
                        cpu6502_noop("INX");
                        cpu6502_noop("INX");
                        cpu6502_noop("INX");
                        cpu6502_1op("STX", "ppu_pointer");
                    } else if (machine == MSX2 || machine == MSX) {
                        if (machine == MSX) {
                            cpuz80_2op("LD", "A", "($002d)");
                            cpuz80_1op("OR", "A");  /* Detect MSX1 and jump to avoid */
                            cpuz80_2op("JR", "Z", "$+8");
                        }
                        cpuz80_2op("LD", "A", "L");
                        cpuz80_2op("OUT", "(VDP+2)", "A");
                        cpuz80_2op("LD", "A", "H");
                        cpuz80_2op("OUT", "(VDP+2)", "A");
                        generic_interrupt_enable();
                    }
                }
            } else if (strcmp(name, "NAMETABLE") == 0) {    /* Select nametable arrangement */
                int type;
                struct node *tree;
                int c;
                
                if (machine != NES)
                    emit_error("CHRRAM is only allowed for NES/Famicom");
                else if (bank_switching == 0)
                    emit_error("It is required a BANK ROM sentence to enable CHRRAM");
                get_lex();
                tree = evaluate_level_0(&type);
                if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                    emit_error("Not a constant expression in CHRRAM");
                    c = 0;
                } else {
                    c = tree->value;
                }
                node_delete(tree);
                if (c < 0 || c > 3)
                    emit_error("NAMETABLE value outside of range 0-3");
                nes_nametable = c;
            } else if (strcmp(name, "CHRRAM") == 0) { /* Select CHRRAM */
                int type;
                struct node *tree;
                int c;
                
                if (machine != NES)
                    emit_error("CHRRAM is only allowed for NES/Famicom");
                else if (bank_switching == 0)
                    emit_error("It is required a BANK ROM sentence to enable CHRRAM");
                get_lex();
                tree = evaluate_level_0(&type);
                if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                    emit_error("Not a constant expression in CHRRAM");
                    c = 0;
                } else {
                    c = tree->value;
                }
                node_delete(tree);
                if (c < 0 || c > 7)
                    emit_error("CHRRAM value outside of range 0-7");
                c = c << 5;
                sprintf(temp, "#%d", c);
                cpu6502_1op("LDA", temp);
                cpu6502_1op("STA", "CHRRAM_BANK");
            } else if (strcmp(name, "CHRROM") == 0) { /* Select CHRROM */
                int type;
                struct node *tree;
                int c;
                
                if (machine != NES)
                    emit_error("CHRROM is only allowed for NES/Famicom");
                get_lex();
                if (lex != C_NAME || strcmp(name, "PATTERN") != 0) {
                    tree = evaluate_level_0(&type);
                    if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                        emit_error("Not a constant expression in CHRROM");
                        c = 0;
                    } else {
                        c = tree->value;
                    }
                    node_delete(tree);
                    if (c + 1 > chrrom_size) {    /* Grow the CHRROM */
                        unsigned char *p;
                        
                        p = realloc(chrrom_data, (c + 1) * CHRROM_PAGE);
                        if (p == NULL) {
                            emit_error("Not enough memory for CHRROM");
                            break;
                        }
                        chrrom_data = p;
                        /* Reset pixel data in new space */
                        for (type = chrrom_size; type < c + 1; type++)
                            reset_chrrom(chrrom_data + chrrom_size * CHRROM_PAGE);
                        chrrom_size = c + 1;
                    }
                    current_chrrom = c;
                    chrrom_pointer = 0;
                }
                if (lex == C_NAME && strcmp(name, "PATTERN") == 0) {
                    get_lex();
                    tree = evaluate_level_0(&type);
                    if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                        emit_error("Not a constant expression in CHRROM");
                        c = 0;
                    } else {
                        c = tree->value;
                    }
                    node_delete(tree);
                    if (c < 0 || c > 511) {
                        emit_error("CHRROM PATTERN out of range 0-511");
                        c = 0;
                    }
                    chrrom_pointer = c * 16;
                }
            } else if (strcmp(name, "MODE") == 0) {
                get_lex();
                if (lex != C_NUM || (value != 0 && value != 1 && value != 2 && value != 4)) {
                    emit_error("bad syntax for MODE");
                    break;
                }
                get_lex();
                if (value == 0) {
                    if (machine == SMS)
                        emit_warning("MODE 0 isn't upward compatible with Sega Genesis/Mega Drive");
                    generic_call("mode_0");
                }
                if (value == 1) {
                    if (machine == SMS)
                        emit_warning("MODE 1 isn't upward compatible with Sega Genesis/Mega Drive");
                    generic_call("mode_1");
                    module.mode_1 = 1;
                }
                if (value == 2) {
                    if (machine == SMS)
                        emit_warning("MODE 2 isn't upward compatible with Sega Genesis/Mega Drive");
                    generic_call("mode_2");
                    module.mode_2 = 1;
                }
                if (value == 4) {
                    if (machine != SMS && machine != MSX2)
                        emit_error("MODE 4 not supported by this platform");
                    generic_call("mode_4");
                }
            } else if (strcmp(name, "SCREEN") == 0) {  /* Copy screen */
                struct label *array;
                
                get_lex();
                if (lex != C_NAME) {
                    emit_error("bad syntax for SCREEN");
                    break;
                }
                if (strcmp(name, "ENABLE") == 0) {
                    get_lex();
                    generic_call("ENASCR");
                } else if (strcmp(name, "DISABLE") == 0) {
                    get_lex();
                    generic_call("DISSCR");
                } else {
                    array = array_search(name);
                    if (array != NULL) {
                        strcpy(assigned, ARRAY_PREFIX);
                        strcat(assigned, name);
                    } else {
                        array = label_search(name);
                        if (array == NULL) {
                            array = label_add(name);
                        }
                        array->used |= LABEL_USED;
                        strcpy(assigned, LABEL_PREFIX);
                        strcat(assigned, name);
                    }
                    get_lex();
                    if (lex == C_COMMA) {  /* There is a second argument? */
                        struct node *final;
                        struct node *addr;
                        int type;
                        int c;
                        
                        get_lex();
                        addr = node_create(N_ADDR, 0, NULL, NULL);
                        addr->label = array;
                        final = evaluate_level_0(&type);    /* Source offset */
                        if ((type & MAIN_TYPE) == TYPE_8)
                            final = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, final, NULL);
                        if (machine == SMS)
                            final = node_create(N_MUL16, 0, final, node_create(N_NUM16, 2, NULL, NULL));
                        final = node_create(N_PLUS16, 0, addr, final);
                        node_label(final);
                        node_generate(final, 0);
                        node_delete(final);
                        if (target == CPU_6502) {
                            cpu6502_noop("PHA");
                            cpu6502_noop("TYA");
                            cpu6502_noop("PHA");
                        } else if (target == CPU_9900) {
                            cpu9900_2op("mov","r0","r9");
                        } else {
                            cpuz80_1op("PUSH", "HL");
                        }
                        if (lex != C_COMMA) {
                            emit_error("missing comma after second parameter in SCREEN");
                            break;
                        }
                        get_lex();
                        final = evaluate_level_0(&type);    /* Target offset */
                        if ((type & MAIN_TYPE) == TYPE_8)
                            final = node_create((type & TYPE_SIGNED) ? N_EXTEND8S : N_EXTEND8, 0, final, NULL);
                        if (machine == SMS)
                            final = node_create(N_MUL16, 0, final, node_create(N_NUM16, 2, NULL, NULL));
                        if (machine == SMS)
                            c = 0x3800;
                        else if (machine == NES)
                            c = 0x2000;
                        else
                            c = 0x1800;
                        final = node_create(N_PLUS16, 0, node_create(N_NUM16, c, NULL, NULL), final);
                        node_label(final);
                        node_generate(final, 0);
                        node_delete(final);
                        if (target == CPU_6502) {
                            cpu6502_1op("STA", "pointer");
                            cpu6502_1op("STY", "pointer+1");
                        } else if (target == CPU_9900) {
                            cpu9900_2op("mov","r0","r8");
                        } else {
                            cpuz80_1op("PUSH", "HL");
                        }
                        if (lex != C_COMMA) {
                            emit_error("missing comma after third parameter in SCREEN");
                            break;
                        }
                        get_lex();
                        final = evaluate_level_0(&type);    /* Source/target Width */
                        if ((type & MAIN_TYPE) == TYPE_16)
                            final = node_create(N_REDUCE16, 0, final, NULL);
                        node_label(final);
                        node_generate(final, 0);
                        node_delete(final);
                        if (target == CPU_6502) {
                            cpu6502_noop("PHA");
                        } else if (target == CPU_9900) {
                            cpu9900_2op("mov","r0","r6");
                        } else {
                            cpuz80_1op("PUSH", "AF");
                        }
                        if (lex != C_COMMA) {
                            emit_error("missing comma after fourth parameter in SCREEN");
                            break;
                        }
                        get_lex();
                        final = evaluate_level_0(&type);    /* Source/target height */
                        if ((type & MAIN_TYPE) == TYPE_16)
                            final = node_create(N_REDUCE16, 0, final, NULL);
                        node_label(final);
                        node_generate(final, 0);
                        node_delete(final);
                        if (lex == C_COMMA) {   /* Sixth argument for SCREEN (stride width) */
                            if (target == CPU_6502) {
                                cpu6502_noop("PHA");
                            } else if (target == CPU_9900) {
                                cpu9900_2op("mov","r0","r4");
                            } else {
                                cpuz80_1op("PUSH", "AF");
                            }
                            get_lex();
                            final = evaluate_level_0(&type);
                            if (target == CPU_6502) {
                                if ((type & MAIN_TYPE) == TYPE_8)
                                    final = node_create(N_EXTEND8, 0, final, NULL);
                            } else {
                                if ((type & MAIN_TYPE) == TYPE_16)
                                    final = node_create(N_REDUCE16, 0, final, NULL);
                            }
                            node_label(final);
                            node_generate(final, 0);
                            node_delete(final);
                            if (target == CPU_6502) {
                                cpu6502_noop("TAX");
                                cpu6502_noop("PLA");
                                cpu6502_1op("STA", "temp2+1");
                                cpu6502_noop("PLA");
                                cpu6502_1op("STA", "temp2");
                            } else if (target == CPU_9900) {
                                cpu9900_2op("mov","r0","r5");
                            }
                        } else {
                            if (target == CPU_6502) {
                                cpu6502_1op("STA", "temp2+1");
                                cpu6502_noop("PLA");
                                cpu6502_1op("STA", "temp2");
                                cpu6502_noop("TAX");    /* Copy previous width... */
                                cpu6502_1op("LDY", "#0");   /* ...as stride width */
                            } else if (target == CPU_9900) {
                                cpu9900_2op("mov","r0","r4");
                                cpu9900_2op("mov","r6","r5");   /* copy width as stride width */
                            } else {
                                cpuz80_2op("LD", "B", "A");
                                cpuz80_1op("POP", "AF");   /* Extract previous width */
                                cpuz80_1op("PUSH", "AF");  /* Save width */
                                cpuz80_1op("PUSH", "BC");  /* Save height */
                            }
                        }
                        if (target == CPU_6502) {
                            cpu6502_noop("PLA");
                            cpu6502_1op("STA","temp+1");
                            cpu6502_noop("PLA");
                            cpu6502_1op("STA","temp");
                        }   /* 9900 already covered */
                        module.cpyblk = 1;
                        generic_call("CPYBLK");
                    } else {
                        if (target == CPU_6502) {
                            if (machine == NES) {
                                sprintf(temp, "#%s", assigned);
                                cpu6502_1op("LDA", temp);
                                strcat(temp, ">>8");
                                cpu6502_1op("LDY", temp);
                                cpu6502_1op("STA", "temp");
                                cpu6502_1op("STY", "temp+1");
                                cpu6502_1op("LDA", "#$f0");
                                cpu6502_1op("LDY", "#0");
                                cpu6502_1op("STA", "temp2");
                                cpu6502_1op("STY", "temp2+1");
                                cpu6502_1op("LDA", "#$00");
                                cpu6502_1op("LDY", "#$20");
                                cpu6502_1op("STA", "pointer");
                                cpu6502_1op("STY", "pointer+1");
                                cpu6502_1op("JSR", "LDIRVM4");
                            } else {
                                sprintf(temp, "#%s", assigned);
                                cpu6502_1op("LDA", temp);
                                strcat(temp, ">>8");
                                cpu6502_1op("LDY", temp);
                                cpu6502_1op("STA", "temp");
                                cpu6502_1op("STY", "temp+1");
                                cpu6502_1op("LDA", "#0");
                                cpu6502_1op("LDY", "#3");
                                cpu6502_1op("STA", "temp2");
                                cpu6502_1op("STY", "temp2+1");
                                cpu6502_1op("LDA", "#$00");
                                cpu6502_1op("LDY", "#$18");
                                cpu6502_1op("STA", "pointer");
                                cpu6502_1op("STY", "pointer+1");
                                generic_interrupt_disable();
                                cpu6502_1op("JSR", "LDIRVM");
                                generic_interrupt_enable();
                            }
                        } else if (target == CPU_9900) {
                            cpu9900_2op("li","r0",">1800");
                            cpu9900_2op("li","r2",assigned);
                            cpu9900_2op("li","r3",">0300");
                            generic_interrupt_disable();
                            cpu9900_1op("bl","@jsr");
                            cpu9900_1op("data","LDIRVM");
                            generic_interrupt_enable();
                        } else {
                            cpuz80_2op("LD", "HL", assigned);
                            cpuz80_2op("LD", "DE", (machine == SMS ? "$3800" : "$1800"));
                            cpuz80_2op("LD", "BC", (machine == SMS ? "$0600" : "$0300"));
                            generic_interrupt_disable();
                            cpuz80_1op("CALL", "LDIRVM");
                            generic_interrupt_enable();
                        }
                    }
                }
            } else if (strcmp(name, "PLAY") == 0) {
                int c;
                
                get_lex();
                if (lex != C_NAME) {
                    emit_error("bad syntax for PLAY");
                    break;
                }
                music_used = 1;
                if (strcmp(name, "OFF") == 0) {
                    get_lex();
                    if (target == CPU_6502) {
                        cpu6502_1op("LDA", "#music_silence");
                        cpu6502_1op("LDY", "#music_silence>>8");
                    } else if (target == CPU_9900) {
                        cpu9900_2op("li", "r0", "music_silence");
                    } else {
                        cpuz80_2op("LD", "HL", "music_silence");
                    }
                    generic_call("music_play");
                } else if (strcmp(name, "NONE") == 0) {
                    get_lex();
                    if (target == CPU_6502) {
                        cpu6502_1op("LDA", "#0");
                        cpu6502_1op("STA", "music_mode");
                    } else if (target == CPU_9900) {
                        cpu9900_1op("clr", "r0");
                        cpu9900_2op("movb", "r0", "@music_mode");
                    } else {
                        cpuz80_1op("XOR", "A");
                        cpuz80_2op("LD", "(music_mode)", "A");
                    }
                } else if (strcmp(name, "SIMPLE") == 0) {
                    get_lex();
                    c = 3;
                    if (lex == C_NAME && strcmp(name, "NO") == 0) {
                        get_lex();
                        if (lex == C_NAME && strcmp(name, "DRUMS") == 0) {
                            get_lex();
                            c = 2;
                        } else {
                            emit_error("only allowed PLAY SIMPLE NO DRUMS");
                        }
                    }
                    if (target == CPU_6502) {
                        sprintf(temp, "#%d", c);
                        cpu6502_1op("LDA", temp);
                        cpu6502_1op("STA", "music_mode");
                    } else if (target == CPU_9900) {
                        sprintf(temp, "%d   ; %d*256", c*256, c);
                        cpu9900_2op("li", "r0", temp);
                        cpu9900_2op("movb", "r0", "@music_mode");
                    } else {
                        sprintf(temp, "%d", c);
                        cpuz80_2op("LD", "A", temp);
                        cpuz80_2op("LD", "(music_mode)", "A");
                    }
                } else if (strcmp(name, "FULL") == 0) {
                    get_lex();
                    c = 5;
                    if (lex == C_NAME && strcmp(name, "NO") == 0) {
                        get_lex();
                        if (lex == C_NAME && strcmp(name, "DRUMS") == 0) {
                            get_lex();
                            c = 4;
                        } else {
                            emit_error("only allowed PLAY FULL NO DRUMS");
                        }
                    }
                    if (target == CPU_6502) {
                        sprintf(temp, "#%d", c);
                        cpu6502_1op("LDA", temp);
                        cpu6502_1op("STA", "music_mode");
                    } else if (target == CPU_9900) {
                        sprintf(temp, "%d   ; %d*256", c*256, c);
                        cpu9900_2op("li", "r0", temp);
                        cpu9900_2op("movb", "r0", "@music_mode");
                    } else {
                        sprintf(temp, "%d", c);
                        cpuz80_2op("LD", "A", temp);
                        cpuz80_2op("LD", "(music_mode)", "A");
                    }
                } else if (strcmp(name, "FM") == 0) {
                    get_lex();
                    if (machine != MSX && machine != MSX2 && machine != SMS)
                        emit_warning("PLAY FM only allowed for MSX/MSX2/SMS");
                    if (lex == C_NAME && strcmp(name, "ON") == 0) {
                        get_lex();
                        cpuz80_2op("LD", "A", "1");
                        cpuz80_2op("LD", "(fm_enabled)", "A");
                    } else if (lex == C_NAME && strcmp(name, "OFF") == 0) {
                        get_lex();
                        cpuz80_1op("CALL", "turn_off_fm");
                        cpuz80_1op("XOR", "A");
                        cpuz80_2op("LD", "(fm_enabled)", "A");
                    } else {
                        emit_error("syntax error in PLAY FM");
                    }
                } else if (strcmp(name, "INSTRUMENT") == 0) {
                    get_lex();
                    if (machine != MSX && machine != MSX2 && machine != SMS)
                        emit_warning("PLAY INSTRUMENT only allowed for MSX/MSX2/SMS");
                    if (lex == C_NAME && strcmp(name, "VARPTR") == 0) {
                        struct node *source = NULL;

                        source = evaluate_save_expression(1, TYPE_16);  /* CPU address (variable) */
                        node_generate(source, 0);
                        cpuz80_1op("CALL", "program_fm");
                        node_delete(source);
                    } else {
                        type = evaluate_expression(1, TYPE_8, 0);
                        if (target == CPU_Z80)
                            cpuz80_2op("LD", "(fm_inst)", "A");
                        if (lex != C_COMMA)
                            emit_error("missing comma");
                        else
                            get_lex();
                        type = evaluate_expression(1, TYPE_8, 0);
                        if (target == CPU_Z80)
                            cpuz80_2op("LD", "(fm_inst+1)", "A");
                        if (lex != C_COMMA)
                            emit_error("missing comma");
                        else
                            get_lex();
                        type = evaluate_expression(1, TYPE_8, 0);
                        if (target == CPU_Z80)
                            cpuz80_2op("LD", "(fm_inst+2)", "A");
                        if (lex != C_COMMA)
                            emit_error("missing comma");
                        else
                            get_lex();
                        type = evaluate_expression(1, TYPE_8, 0);
                        if (target == CPU_Z80)
                            cpuz80_2op("LD", "(fm_inst+3)", "A");
                    }
                } else {
                    struct label *label;
                    
                    label = label_search(name);
                    if (label == NULL) {
                        label = label_add(name);
                    }
                    label->used |= LABEL_USED;
                    if (target == CPU_6502) {
                        strcpy(temp, "#" LABEL_PREFIX);
                        strcat(temp, name);
                        cpu6502_1op("LDA", temp);
                        strcat(temp, ">>8");
                        cpu6502_1op("LDY", temp);
                    } else if (target == CPU_9900) {
                        strcpy(temp, LABEL_PREFIX);
                        strcat(temp, name);
                        cpu9900_2op("li", "r0", temp);
                    } else {
                        strcpy(temp, LABEL_PREFIX);
                        strcat(temp, name);
                        cpuz80_2op("LD", "HL", temp);
                    }
                    generic_call("music_play");
                    get_lex();
                }
            } else if (strcmp(name, "MUSIC") == 0) {
                int arg;
                static int previous[4];
                unsigned int notes;
                int note;
                int c;
                
                generic_dump();
                get_lex();
                notes = 0;
                arg = 0;
                while (1) {
                    if (lex != C_NAME && lex != C_MINUS) {
                        emit_error("bad syntax for MUSIC");
                        break;
                    }
                    if (lex == C_MINUS) {
                        /* Nothing to do */
                    } else if (arg == 0 && strcmp(name, "REPEAT") == 0) {
                        get_lex();
                        notes = 0xfd;
                        break;
                    } else if (arg == 0 && strcmp(name, "STOP") == 0) {
                        get_lex();
                        notes = 0xfe;
                        break;
                    } else if (arg == 3) {
                        if (name[0] != 'M' || name[1] < '1' || name[1] > '3') {
                            emit_error("bad syntax for drum in MUSIC");
                            break;
                        }
                        notes |= (name[1] - '0') << ((arg & 3) * 8);
                    } else if (strcmp(name, "S") == 0) {
                        notes |= 0x3f << ((arg & 3) * 8);
                    } else {
                        notes |= previous[arg] << ((arg & 3) * 8);
                        c = 0;
                        switch (name[c++]) {
                            case 'C': note = 0; break;
                            case 'D': note = 2; break;
                            case 'E': note = 4; break;
                            case 'F': note = 5; break;
                            case 'G': note = 7; break;
                            case 'A': note = 9; break;
                            case 'B': note = 11; break;
                            default:
                                note = 0;
                                emit_error("bad syntax for note in MUSIC");
                                break;
                        }
                        switch (name[c++]) {
                            case '2': note += 0 * 12; break;
                            case '3': note += 1 * 12; break;
                            case '4': note += 2 * 12; break;
                            case '5': note += 3 * 12; break;
                            case '6': note += 4 * 12; break;
                            case '7': if (note == 0) { note += 5 * 12; break; }
                            default:
                                emit_error("bad syntax for note in MUSIC");
                                break;
                        }
                        note++;
                        if (name[c] == '#') {
                            note++;
                            c++;
                        }
                        if (name[c] == 'W') {
                            previous[arg] = 0x00;
                            notes &= ~(0xc0 << ((arg & 3) * 8));
                            notes |= previous[arg] << ((arg & 3) * 8);
                        } else if (name[c] == 'X') {
                            previous[arg] = 0x40;
                            notes &= ~(0xc0 << ((arg & 3) * 8));
                            notes |= previous[arg] << ((arg & 3) * 8);
                        } else if (name[c] == 'Y') {
                            previous[arg] = 0x80;
                            notes &= ~(0xc0 << ((arg & 3) * 8));
                            notes |= previous[arg] << ((arg & 3) * 8);
                        } else if (name[c] == 'Z') {
                            previous[arg] = 0xc0;
                            notes &= ~(0xc0 << ((arg & 3) * 8));
                            notes |= previous[arg] << ((arg & 3) * 8);
                        }
                        notes |= note << ((arg & 3) * 8);
                    }
                    get_lex();
                    arg++;
                    if (lex != C_COMMA)
                        break;
                    if (arg == 4) {
                        emit_error("too many arguments for MUSIC");
                        break;
                    }
                    get_lex();
                }
                if (target == CPU_9900) {
                    fprintf(output, "\tbyte >%02x,>%02x,>%02x,>%02x\n", notes & 0xff, (notes >> 8) & 0xff, (notes >> 16) & 0xff, (notes >> 24) & 0xff);
                } else {
                    fprintf(output, "\tdb $%02x,$%02x,$%02x,$%02x\n", notes & 0xff, (notes >> 8) & 0xff, (notes >> 16) & 0xff, (notes >> 24) & 0xff);
                }
            } else if (strcmp(name, "SOUND") == 0) {
                get_lex();
                if (lex != C_NUM) {
                    emit_error("syntax error in SOUND");
                } else {
                    if (value < 10 && machine == NES) {
                        emit_warning("using SOUND 0-9 with NES/Famicom target");
                    } else if (value >= 0 && value <= 4 && (machine == MSX || machine == MSX2 || machine == SVI || machine == EINSTEIN || machine == NABU)) {
                        emit_warning("using SOUND 0-3 with AY-3-8910 target");
                    } else if (value >= 5 && value <= 9 && machine != MSX && machine != MSX2 && machine != COLECOVISION_SGM && machine != SVI && machine != SORD && machine != MEMOTECH && machine != NABU) {
                        emit_warning("using SOUND 5-9 with SN76489 target");
                    }
                    switch (value) {
                        /* Sound handling for SN76489 */
                        case 0:
                            module.sn76489 = 1;
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (target == CPU_6502) {
                                    cpu6502_1op("LDX", "#128");
                                } else if (target == CPU_9900) {
                                    cpu9900_2op("li", "r2", ">8000");
                                } else {
                                    cpuz80_2op("LD", "A", "$80");
                                }
                                generic_call("sn76489_freq");
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    cpu6502_1op("LDX", "#144");
                                } else if (target == CPU_9900) {
                                    cpu9900_2op("li", "r2", ">9000");
                                } else {
                                    cpuz80_2op("LD", "B", "$90");
                                }
                                generic_call("sn76489_vol");
                            }
                            break;
                        case 1:
                            module.sn76489 = 1;
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (target == CPU_6502) {
                                    cpu6502_1op("LDX", "#160");
                                } else if (target == CPU_9900) {
                                    cpu9900_2op("li", "r2", ">a000");
                                } else {
                                    cpuz80_2op("LD", "A", "$a0");
                                }
                                generic_call("sn76489_freq");
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    cpu6502_1op("LDX", "#176");
                                } else if (target == CPU_9900) {
                                    cpu9900_2op("li", "r2", ">b000");
                                } else {
                                    cpuz80_2op("LD", "B", "$b0");
                                }
                                generic_call("sn76489_vol");
                            }
                            break;
                        case 2:
                            module.sn76489 = 1;
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (target == CPU_6502) {
                                    cpu6502_1op("LDX", "#192");
                                } else if (target == CPU_9900) {
                                    cpu9900_2op("li", "r2", ">c000");
                                } else {
                                    cpuz80_2op("LD", "A", "$c0");
                                }
                                generic_call("sn76489_freq");
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    cpu6502_1op("LDX", "#208");
                                } else if (target == CPU_9900) {
                                    cpu9900_2op("li", "r2", ">d000");
                                } else {
                                    cpuz80_2op("LD", "B", "$d0");
                                }
                                generic_call("sn76489_vol");
                            }
                            break;
                        case 3:
                            module.sn76489 = 1;
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_8, 0);
                                generic_call("sn76489_control");
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    cpu6502_1op("LDX", "#240");
                                } else if (target == CPU_9900) {
                                    cpu9900_2op("li", "r2", ">f000");
                                } else {
                                    cpuz80_2op("LD", "B", "$f0");
                                }
                                generic_call("sn76489_vol");
                            }
                            break;
                        /* Sound handling for AY-3-8910 */
                        case 5:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do - could consider SID Blaster... */
                                } else {
                                    cpuz80_2op("LD", "A", "$00");
                                    cpuz80_1op("CALL", "ay3_freq");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do - could consider SID Blaster... */
                                } else {
                                    cpuz80_2op("LD", "B", "$08");
                                    cpuz80_1op("CALL", "ay3_reg");
                                }
                            }
                            break;
                        case 6:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do - could consider SID Blaster... */
                                } else {
                                    cpuz80_2op("LD", "A", "$02");
                                    cpuz80_1op("CALL", "ay3_freq");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do - could consider SID Blaster... */
                                } else {
                                    cpuz80_2op("LD", "B", "$09");
                                    cpuz80_1op("CALL", "ay3_reg");
                                }
                            }
                            break;
                        case 7:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do - could consider SID Blaster... */
                                } else {
                                    cpuz80_2op("LD", "A", "$04");
                                    cpuz80_1op("CALL", "ay3_freq");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do - could consider SID Blaster... */
                                } else {
                                    cpuz80_2op("LD", "B", "$0a");
                                    cpuz80_1op("CALL", "ay3_reg");
                                }
                            }
                            break;
                        case 8:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do */
                                } else {
                                    cpuz80_2op("LD", "A", "$0b");
                                    cpuz80_1op("CALL", "ay3_freq");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do */
                                } else {
                                    cpuz80_2op("LD", "B", "$0d");
                                    cpuz80_1op("CALL", "ay3_reg");
                                }
                            }
                            break;
                        case 9:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do */
                                } else {
                                    cpuz80_2op("LD", "B", "$06");
                                    cpuz80_1op("CALL", "ay3_reg");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (target == CPU_6502) {
                                    /* Nothing to do */
                                } else if (target == CPU_9900) {
                                    /* Nothing to do */
                                } else {
                                    cpuz80_1op("AND", "$3f");
                                    if (machine == EINSTEIN || machine == NABU) {
                                        cpuz80_1op("OR", "$40");
                                    } else {
                                        /* Protect these MSX1/MSX2 machines! */
                                        cpuz80_1op("OR", "$80");
                                    }
                                    cpuz80_2op("LD", "B", "$07");
                                    cpuz80_1op("CALL", "ay3_reg");
                                }
                            }
                            break;
                        /* Sound handling for NES */
                        case 10:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$4002");
                                    cpu6502_1op("STY", "$4003");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$4000");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$4001");
                                }
                            }
                            break;
                        case 11:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$4006");
                                    cpu6502_1op("STY", "$4007");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$4004");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$4005");
                                }
                            }
                            break;
                        case 12:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$400a");
                                    cpu6502_1op("STY", "$400b");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$4008");
                                }
                            }
                            break;
                        case 14:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            if (lex != C_COMMA) {
                                type = evaluate_expression(1, TYPE_16, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$400e");
                                    cpu6502_1op("STY", "$400f");
                                }
                            }
                            if (lex == C_COMMA) {
                                get_lex();
                                type = evaluate_expression(1, TYPE_8, 0);
                                if (machine == NES) {
                                    cpu6502_1op("STA", "$400c");
                                }
                            }
                            break;
                        case 15:
                            get_lex();
                            if (lex != C_COMMA) {
                                emit_error("missing comma in sound");
                            } else {
                                get_lex();
                            }
                            type = evaluate_expression(1, TYPE_8, 0);
                            if (machine == NES) {
                                cpu6502_1op("STA", "$4015");
                            }
                            break;
                        default:
                            emit_error("SOUND with unhandled channel number");
                            break;
                    }
                }
            } else if (strcmp(name, "CALL") == 0) {        /* Call assembly language */
                struct node *tree;
                
                get_lex();
                tree = process_usr(1);
                node_label(tree);
                node_generate(tree, 0);
                node_delete(tree);
            } else if (strcmp(name, "ASM") == 0) {  /* ASM statement for inserting assembly code */
                int c;
                
                generic_dump();
                c = line_pos;
                while (c < line_size && isspace(line[c]))
                    c++;
                while (c < line_size && !isspace(line[c]))
                    c++;
                if (line[c - 1] == ':')
                    lex_skip_spaces();
                if (target == CPU_9900) {
                    /* check for and remap INCBIN */
                    if (strncmp(&line[line_pos]," INCBIN", 7) == 0) {
                        memcpy(&line[line_pos],"  bcopy", 7);
                    }
                }
                fprintf(output, "%s\n", &line[line_pos]);
                /* The assembler code can change any register */
                if (target == CPU_6502)
                    cpu6502_empty();
                if (target == CPU_9900)
                    cpu9900_empty();
                if (target == CPU_Z80)
                    cpuz80_empty_all();
                line_pos = line_size;
                get_lex();
            } else if (strcmp(name, "BANK") == 0) {
                get_lex();
                if (lex == C_NAME && strcmp(name, "ROM") == 0) {
                    get_lex();
                    if (lex != C_NUM) {
                        emit_error("Bad syntax for BANK ROM");
                    } else if (value != 128 && value != 256 && value != 512 && value != 1024) {
                        /* TODO: TI can do 2MB as it stands, and 32MB with the scheme. But leaving at 1MB for now. */
                        emit_error("BANK ROM not 128, 256, 512 or 1024");
                        get_lex();
                    } else if (bank_switching != 0) {
                        emit_error("BANK ROM used twice");
                        get_lex();
                    } else {
                        if (machine == SVI || machine == SORD || machine == MEMOTECH || machine == CREATIVISION || machine == EINSTEIN || machine == PV2000) {
                            emit_error("Bank-switching not supported with current platform");
                        } else if (machine == NES && (value == 128 || value == 1024)) {
                            emit_error("NES/Famicom only supports 256 or 512 k ROM size");
                        } else {
                            bank_switching = 1;
                            bank_rom_size = value;
                            bank_current = 0;
                        }
                        get_lex();
                    }
                } else if (lex == C_NAME && strcmp(name, "SELECT") == 0) {
                    int c;
                    struct node *tree;
                    int type;
                    
                    get_lex();
                    tree = evaluate_level_0(&type);
                    if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                        emit_error("not a constant expression in BANK SELECT");
                        node_delete(tree);
                        break;
                    }
                    c = tree->value;
                    node_delete(tree);
                    if (bank_switching == 0) {
                        emit_error("Using BANK SELECT without BANK ROM");
                    } else {
                        if (machine == TI994A) {
                            /* the TI needs to use 8k banks, so our masks are different */
                            c += 2;   /* reserving 3 banks (0,1,2) for 'fixed' space */

                            if (bank_rom_size == 128)
                                c &= 0x0f;
                            else if (bank_rom_size == 256)
                                c &= 0x1f;
                            else if (bank_rom_size == 512)
                                c &= 0x3f;
                            else
                                c &= 0x7f;
                            
                            c = 0x6000+(c*2);   /* ROM address to poke */
                            sprintf(temp, "@>%x", c);
                            cpu9900_1op("clr", temp);
                        } else {
                            if (machine == COLECOVISION || machine == COLECOVISION_SGM)
                                c--;
                            if (machine == NES) {
                                c = (c & 0xe0) | ((c - 1) & 0x1f);
                                if ((bank_rom_size == 256 && (c & 0x0f) >= 0x0d) || (bank_rom_size == 512 && (c & 0x1f) >= 0x1d)) {
                                    emit_warning("Selecting bank reserved for CHRROM data");
                                }
                            } else {
                                if (bank_rom_size == 128)
                                    c &= 0x07;
                                else if (bank_rom_size == 256)
                                    c &= 0x0f;
                                else if (bank_rom_size == 512)
                                    c &= 0x1f;
                                else
                                    c &= 0x3f;
                            }
                            if (machine == SG1000 || machine == SMS) {
                                sprintf(temp, "%d", c);
                                cpuz80_2op("LD", "A", temp);
                                cpuz80_2op("LD", "($fffe)", "A");
                            } else if (machine == MSX || machine == MSX2) {
                                if (bank_konami) {
                                    sprintf(temp, "%d", c * 2);
                                    cpuz80_noop("DI");
                                    cpuz80_2op("LD", "A", temp);
                                    cpuz80_2op("LD", "($8000)", "A");
                                    cpuz80_1op("INC", "A");
                                    cpuz80_2op("LD", "($a000)", "A");
                                    cpuz80_noop("EI");
                                } else {
                                    sprintf(temp, "%d", c);
                                    cpuz80_2op("LD", "A", temp);
                                    cpuz80_2op("LD", "($7000)", "A");
                                }
                            } else if (machine == NES) {
                                sprintf(temp, "#%d", c);
                                cpu6502_1op("LDA", temp);
                                cpu6502_1op("ORA", "CHRRAM_BANK");
                                cpu6502_1op("STA", "BANKSEL");
                            } else {
                                if (bank_rom_size == 128)
                                    c |= 0xfff8;
                                else if (bank_rom_size == 256)
                                    c |= 0xfff0;
                                else if (bank_rom_size == 512)
                                    c |= 0xffe0;
                                else
                                    c |= 0xffc0;
                                sprintf(temp, "($%04x)", c);
                                cpuz80_2op("LD", "A", temp);
                            }
                        }
                    }
                } else {
                    int c;
                    int d;
                    struct node *tree;
                    int type;

                    tree = evaluate_level_0(&type);
                    if (tree->type != N_NUM8 && tree->type != N_NUM16) {
                        emit_error("not a constant expression in BANK");
                        node_delete(tree);
                        break;
                    }
                    c = tree->value;
                    node_delete(tree);
                    if (bank_switching == 0) {
                        emit_error("Using BANK without BANK ROM");
                    } else {
                        d = c;
                        if (machine == TI994A) {
                            /* the TI needs to use 8k banks, so our masks are different */
                            c += 2;   /* reserving 3 banks (0,1,2) for 'fixed' space */

                            if (bank_rom_size == 128)
                                c &= 0x0f;
                            else if (bank_rom_size == 256)
                                c &= 0x1f;
                            else if (bank_rom_size == 512)
                                c &= 0x3f;
                            else
                                c &= 0x7f;
                            bank_finish();
                            
                            sprintf(temp, "%d", c);
                            cpu9900_1op("bank", temp);
                            cpu9900_empty();
                        } else {
                            if (machine == COLECOVISION || machine == COLECOVISION_SGM || machine == NES)
                                c--;
                            if (machine == TI994A)
                                c += 2;   /* reserving 3 banks (0,1,2) for 'fixed' space */
                            if (bank_rom_size == 128)
                                c &= 0x07;
                            else if (bank_rom_size == 256)
                                c &= 0x0f;
                            else if (bank_rom_size == 512)
                                c &= 0x1f;
                            else
                                c &= 0x3f;
                            bank_finish();
                            if (machine == NES) {
                                if ((bank_rom_size == 256 && c >= 0x0d) || (bank_rom_size == 512 && c >= 0x1d)) {
                                    emit_error("Using bank reserved for CHRROM data");
                                }
                                sprintf(temp, "$%05x", (c << 14) + 0x0010);
                            } else {
                                sprintf(temp, "$%05x", c << 14);
                            }
                            if (machine == SG1000 || machine == SMS) {
                                cpuz80_1op("FORG", temp);
                                cpuz80_1op("ORG", "$4000");
                            } else if (machine == MSX || machine == MSX2) {
                                cpuz80_1op("FORG", temp);
                                cpuz80_1op("ORG", "$8000");
                            } else if (machine == NES) {
                                cpu6502_1op("FORG", temp);
                                cpu6502_1op("ORG", "$8000");
                            } else {
                                cpuz80_1op("FORG", temp);
                                cpuz80_1op("ORG", "$c000");
                            }
                            cpuz80_empty();
                        }
                        bank_current = d;
                    }
                }
            } else if (strcmp(name, "VDP") == 0 && lex_sneak_peek() == '(') {   /* VDP pseudo-array */
                int vdp_reg;
                
                get_lex();
                if (lex != C_LPAREN)
                    emit_error("Missing left parenthesis in VDP");
                else
                    get_lex();
                if (lex != C_NUM) {
                    emit_error("Not a constant in VDP");
                    vdp_reg = 0;
                } else {
                    vdp_reg = value;
                    get_lex();
                }
                if (lex != C_RPAREN)
                    emit_error("Missing right parenthesis in VDP");
                else
                    get_lex();
                if (lex != C_EQUAL)
                    emit_error("Missing equal sign in VDP");
                else
                    get_lex();
                type = evaluate_expression(1, TYPE_8, 0);
                if (target == CPU_6502) {
                    if (machine == NES) {
                        emit_error("VDP not supported for NES/Famicom");
                    } else {
                        sprintf(temp, "#%d", vdp_reg);
                        cpu6502_1op("LDX", temp);
                        generic_interrupt_disable();
                        cpu6502_1op("JSR", "WRTVDP");
                        generic_interrupt_enable();
                    }
                } else if (target == CPU_9900) {
                    /* Simpler to do inline */
                    sprintf(temp, "%d   ; %d*256+0x8000", vdp_reg*256+0x8000, vdp_reg);
                    cpu9900_2op("li", "r1", temp);
                    generic_interrupt_disable();
                    cpu9900_2op("movb", "r0", "@VDPWADR");
                    cpu9900_2op("movb", "r1", "@VDPWADR");
                    generic_interrupt_enable();
                    /*
                     ** register writes have no risk of overrun
                     */
                } else {
                    cpuz80_2op("LD", "B", "A");
                    sprintf(temp, "%d", vdp_reg);
                    cpuz80_2op("LD", "C", temp);
                    generic_interrupt_disable();
                    cpuz80_1op("CALL", "WRTVDP");
                    generic_interrupt_enable();
                }
            } else if (macro_search(name) != NULL) {  /* Function (macro) */
                if (!replace_macro()) {
                    compile_statement(check_for_else);
                    return;
                }
            } else {
                compile_assignment(0);
            }
        } else {
            last_is_return = 0;
            emit_error("syntax error in statement");
        }
        if (lex != C_COLON)
            break;
        get_lex();
    }
}

/*
 ** Compile a source code file.
 */
void compile_basic(void)
{
    struct label *label;
    int label_exists;
    char *p;
    int skip = 0;
    int if_depth = 0;
    
    current_line = 0;
    while (fgets(line, sizeof(line) - 1, input)) {
        current_line++;

        line_size = (int) strlen(line);
        if (line_size > 0 && line[line_size - 1] == '\n')
            line[--line_size] = '\0';
        if (line_size > 0 && line[line_size - 1] == '\r')
            line[--line_size] = '\0';

        generic_dump();
        fprintf(output, "\t; %s\n", line);
        
        /* For debugging purposes */
/*        fprintf(stderr, "%s\n", line);*/
        
        line_start = 1;
        line_pos = 0;
        label_exists = 0;
        label = NULL;
        get_lex();

        /*
         ** C-style preprocessor #IF, #ELSE, #ENDIF
         ** Currently supports a single nesting level.
         */
        if (lex == C_NAME && name[0] == '#') {
            int inv = 0;
            
            if (strcmp(name, "#IF") == 0 || strcmp(name, "#ELIF") == 0) {
                if (name[1] == 'I') {  /* #IF */
                    if (if_depth) {
                        emit_error("Nested #IF not supported");
                    }
                } else { /* #ELIF */
                    if (!if_depth) {
                        emit_error("#ELIF without matching #IF");
                    }
                    if (if_depth < 0 || !skip) {
                        if_depth = -1;
                        skip = 1;
                        continue;
                    }
                }
                get_lex();
                if (lex == C_NAME) {
                    if (strcmp(name, "NOT") == 0) {
                        get_lex();
                        inv = -1;
                    }
                }
                if_depth = 1;
                if (lex == C_NAME) {
                    struct constant *c = constant_search(name);
                    
                    skip = (!c || (c->value == 0));
                } else if (lex == C_NUM) {
                    skip = (value == 0);
                }
                get_lex();
                if (lex != C_END) {
                    emit_error("Extra characters");            
                }
            } else if (strcmp(name, "#ENDIF") == 0) {
                if (!if_depth) {
                    emit_error("#ENDIF without matching #IF");
                }
                if_depth = 0;
                skip = 0;
                continue;
            } else if (strcmp(name, "#ELSE") == 0) {
                if (if_depth > 0) {
                    skip = !skip;
                } else if (if_depth < 0) {
                    skip = 1;
                } else {
                    emit_error("Unexpected #ELSE. No matching #IF");
                }
                continue;
            }
            if (inv)
                skip = !skip;
        }

        if (skip)
            continue;

        if (lex == C_NAME && name[0] == '#') {
            if (strcmp(name, "#INFO") == 0) {
                get_lex();
                emit_info(name);
                continue;
            } else if (strcmp(name, "#WARNING") == 0) {
                get_lex();
                emit_warning(name);
                continue;
            } else if (strcmp(name, "#ERROR") == 0) {
                get_lex();
                emit_error(name);
                continue;
            }            
        }


        if (lex == C_LABEL) {
            if (value == 0)
                strcpy(global_label, name);
            label = label_search(name);
            if (label != NULL) {
                if (label->used & LABEL_DEFINED) {
                    char buffer[MAX_LINE_SIZE];
                    
                    sprintf(buffer, "already defined '%s' label", name);
                    emit_error(buffer);
                }
            } else {
                label = label_add(name);
            }

            /* first build up the label into temp */
            label->used |= LABEL_DEFINED;
            strcpy(temp, LABEL_PREFIX);
            strcat(temp, name);

            /*
             ** We can look ahead a little - get_lex won't mess with temp[]
             ** and we can use it to tell if the TI port needs to output an EVEN directive.
             */
            get_lex();

            if (target == CPU_9900 && lex == C_NAME && strcmp(name, "PROCEDURE") == 0) {
                /*
                 ** code MUST be even aligned
                 ** this won't trigger for inline labels, but I don't
                 ** think inline labels can become misaligned?
                 */
                cpu9900_noop("even");
            }

            /* Now we can emit the label. Remember, we already get_lex'd */
            generic_label(temp);
            label_exists = 1;
        }
        if (lex == C_NAME) {
            if (strcmp(name, "PROCEDURE") == 0) {
                if (!label_exists)
                    emit_error("PROCEDURE without label in same line");
                else
                    label->used |= LABEL_IS_PROCEDURE;
                if (inside_proc)
                    emit_error("starting PROCEDURE without ENDing previous PROCEDURE");
                get_lex();
                inside_proc = label;
                last_is_return = 0;
            } else if (strcmp(name, "END") == 0 && lex_sneak_peek() != 'I' && lex_sneak_peek() != 'S') {  /* END (and not END IF) */
                if (!inside_proc)
                    emit_warning("END without PROCEDURE");
                else if (loops != NULL)
                    emit_error("Ending PROCEDURE with control block still open");
                get_lex();
                if (!last_is_return)
                    generic_return();
                inside_proc = NULL;
                last_is_return = 0;
            } else if (strcmp(name, "INCLUDE") == 0) {
                int quotes;
                FILE *old_input = input;
                int old_line = current_line;
                char old_file[MAX_LINE_SIZE];

                strcpy(old_file, current_file);
                while (line_pos < line_size && isspace(line[line_pos]))
                    line_pos++;
                
                /* Separate filename, admit use of quotes */
                if (line_pos < line_size && line[line_pos] == '"') {
                    quotes = 1;
                    line_pos++;
                } else {
                    quotes = 0;
                }
                p = &path[0];
                while (p < &path[4095] && line_pos < line_size) {
                    if (quotes && line[line_pos] == '"')
                        break;
                    *p++ = line[line_pos++];
                }
                if (quotes) {
                    if (line_pos >= line_size || line[line_pos] != '"')
                        emit_error("missing quotes in INCLUDE");
                    else
                        line_pos++;
                } else {
                    while (p > &path[0] && isspace(*(p - 1)))
                        p--;
                }
                *p = '\0';
                strcpy(current_file, path);
                input = fopen(path, "r");
                if (input == NULL) {
                    emit_error("INCLUDE not successful");
                } else {
                    compile_basic();
                    fclose(input);
                }
                input = old_input;
                current_line = old_line;
                strcpy(current_file, old_file);
                lex = C_END;
            } else {
                compile_statement(FALSE);
            }
        }
        if (lex != C_END)
            emit_error("Extra characters");
    }
    generic_dump();
}

/*
 ** Process variables
 **
 ** The address is only used in Creativision, NES, and TI994A.
 */
int process_variables(int address)
{
    struct label *label;
    int c;
    int bytes_used;
    int size;
    
    bytes_used = 0;
    for (c = 0; c < HASH_PRIME; c++) {
        label = label_hash[c];
        while (label != NULL) {
            if ((label->used & (LABEL_CALLED_BY_GOTO & LABEL_IS_PROCEDURE)) == (LABEL_CALLED_BY_GOTO | LABEL_IS_PROCEDURE)) {
                fprintf(stderr, "Error: PROCEDURE '%s' jumped in by GOTO\n", label->name);
                err_code = EXIT_FAILURE;
            }
            if ((label->used & (LABEL_CALLED_BY_GOSUB & LABEL_IS_PROCEDURE)) == LABEL_CALLED_BY_GOSUB) {
                fprintf(stderr, "Error: Common label '%s' jumped in by GOSUB\n", label->name);
                err_code = EXIT_FAILURE;
            }
            if (label->used & LABEL_IS_VARIABLE) {
                if (target == CPU_6502) {
                    if (machine == NES) {
                        if ((label->used & MAIN_TYPE) == TYPE_8) {
                            if (address < 0x0300 && address + 1 > 0x0140)
                                address = 0x0300;
                            sprintf(temp, "%s%s:\tequ $%04x", LABEL_PREFIX, label->name, address);
                            address++;
                            bytes_used++;
                        } else {
                            if (address < 0x0300 && address + 2 > 0x0140)
                                address = 0x0300;
                            sprintf(temp, "%s%s:\tequ $%04x", LABEL_PREFIX, label->name, address);
                            address += 2;
                            bytes_used += 2;
                        }
                    } else {
                        if ((label->used & MAIN_TYPE) == TYPE_8) {
                            if (address < 0x0200 && address + 1 > 0x0140)
                                address = 0x0200;
                            sprintf(temp, "%s%s:\tequ $%04x", LABEL_PREFIX, label->name, address);
                            address++;
                            bytes_used++;
                        } else {
                            if (address < 0x0200 && address + 2 > 0x0140)
                                address = 0x0200;
                            sprintf(temp, "%s%s:\tequ $%04x", LABEL_PREFIX, label->name, address);
                            address += 2;
                            bytes_used += 2;
                        }
                    }
                    fprintf(output, "%s\n", temp);
                } else if (target == CPU_9900) {
                    /* using the cpu9900_xxop() functions to get the character remapping */
                    if ((label->used & MAIN_TYPE) == TYPE_16 && (bytes_used & 1) != 0) {
                        cpu9900_noop("even");
                        ++bytes_used;
                    }
                    
                    strcpy(temp, LABEL_PREFIX);
                    strcat(temp, label->name);
                    strcat(temp, ":");
                    cpu9900_label(temp);
                    if ((label->used & MAIN_TYPE) == TYPE_8) {
                        cpu9900_1op("bss", "1");
                        bytes_used++;
                    } else {
                        cpu9900_1op("bss", "2");
                        bytes_used += 2;
                    }
                } else {
                    strcpy(temp, LABEL_PREFIX);
                    strcat(temp, label->name);
                    strcat(temp, ":\t");
                    if ((label->used & MAIN_TYPE) == TYPE_8) {
                        strcat(temp, "rb 1");
                        bytes_used++;
                    } else {
                        strcat(temp, "rb 2");
                        bytes_used += 2;
                    }
                    fprintf(output, "%s\n", temp);
                }
                
                /* Warns of variables only read or only written */
                if ((label->used & LABEL_VAR_ACCESS) == LABEL_VAR_READ) {
                    if (option_warnings)
                        fprintf(stderr, "Warning: variable '%s' read but never assigned\n", label->name);
                }
                if ((label->used & LABEL_VAR_ACCESS) == LABEL_VAR_WRITE) {
                    if (option_warnings)
                        fprintf(stderr, "Warning: variable '%s' assigned but never read\n", label->name);
                }
                
            }
            label = label->next;
        }
    }
    for (c = 0; c < HASH_PRIME; c++) {
        label = array_hash[c];
        while (label != NULL) {
            if (label->name[0] == '#')
                size = 2;
            else
                size = 1;
            size *= label->length;
            if (target == CPU_6502) {
                if (machine == NES) {
                    if (address < 0x0300 && address + size > 0x0140)
                        address = 0x0300;
                } else {
                    if (address < 0x0200 && address + size > 0x0140)
                        address = 0x0200;
                }
                sprintf(temp, ARRAY_PREFIX "%s:\tequ $%04x", label->name, address);
                address += size;
                fprintf(output, "%s\n", temp);
            } else if (target == CPU_9900) {
                if ((bytes_used & 1) != 0) {
                    cpu9900_noop("even");
                    ++bytes_used;
                }
                
                strcpy(temp, ARRAY_PREFIX);
                strcat(temp, label->name);
                strcat(temp, ":");
                cpu9900_label(temp);

                sprintf(temp, "%d", size);
                cpu9900_1op("bss", temp);
                address += size;
            } else {
                sprintf(temp, ARRAY_PREFIX "%s:\trb %d", label->name, size);
                fprintf(output, "%s\n", temp);
            }
            bytes_used += size;
            label = label->next;
        }
    }
    fprintf(output, "ram_end:\n");
    return bytes_used;
}

/*
 ** Main program
 */
int main(int argc, char *argv[])
{
    FILE *prologue;
    int c;
    char *p;
    char *p1;
    int bytes_used;
    int available_bytes;
    time_t actual;
    struct tm *date;
    int extra_ram;
    int small_rom;
    int cpm_option;
    int pencil;
    char hex;
    struct constant *machine_constant;
    int base_ram;
    int memory_size;
    int stack;
    
    actual = time(0);
    date = localtime(&actual);

    fprintf(stderr, "\nCVBasic compiler " VERSION "\n");
    fprintf(stderr, "(c) 2024-2026 Oscar Toledo G. https://nanochess.org/\n\n");
    
    if (argc < 3) {
        fprintf(stderr, "Usage:\n");
        fprintf(stderr, "\n");
        machine = COLECOVISION;
        while (machine < TOTAL_TARGETS) {
            if (machine == COLECOVISION)
                fprintf(stderr, "    cvbasic [-DCONST=5] input.bas output.asm [library_path]\n");
            else
                fprintf(stderr, "    cvbasic --%s input.bas output.asm [library_path]\n", consoles[machine].name);
            if (consoles[machine].options[0])
                fprintf(stderr, "    cvbasic --%s %s input.bas output.asm [library_path]\n", consoles[machine].name, consoles[machine].options);
            fprintf(stderr, "        %s\n",
                    consoles[machine].description);
            machine++;
        }
        fprintf(stderr, "\n");
        fprintf(stderr, "    By default, it will generate assembler files for Colecovision.\n");
        fprintf(stderr, "    The library_path argument is optional so you can provide a\n");
        fprintf(stderr, "    path where the prologue and epilogue files are available.\n");
#ifdef ASM_LIBRARY_PATH
        fprintf(stderr, "    Default: '" DEFAULT_ASM_LIBRARY_PATH "'\n");
#endif
        fprintf(stderr, "\n");
        fprintf(stderr, "    It will return a zero error code if compilation was\n");
        fprintf(stderr, "    successful, or non-zero otherwise.\n\n");
        fprintf(stderr, "Many thanks to acadiel, Albert, abeker, an3ss, aotta, artrag,\n");
        fprintf(stderr, "atari2600land, carlsson, chalkyw64, CrazyBoss, drfloyd, gemintronic,\n");
        fprintf(stderr, "Jess Ragan, Kamshaft, Kiwi, MADrigal, pixelboy, Revontuli, SiRioKD,\n");
        fprintf(stderr, "Tarzilla, Tony Cruise, tursilion, unhuman, vefose, visrealm, \n");
        fprintf(stderr, "wavemotion, and youki.\n");
        fprintf(stderr, "\n");
        exit(EXIT_FAILURE);
    }
    
    /*
     ** Select target machine.
     */
    c = 1;
    if (argv[c][0] == '-' && argv[c][1] == '-') {
        machine = COLECOVISION;
        while (machine < TOTAL_TARGETS) {
            p = &argv[c][2];
            p1 = consoles[machine].name;
            while (*p && tolower(*p) == tolower(*p1)) {
                p++;
                p1++;
            }
            if (*p == '\0' && *p1 == '\0')  /* Exact match */
                break;
            machine++;
        }
        if (machine == TOTAL_TARGETS) {
            fprintf(stderr, "Unknown target: %s\n", argv[c]);
            exit(EXIT_FAILURE);
        }
        target = consoles[machine].target;
        c++;
    } else {
        machine = COLECOVISION;
        target = CPU_Z80;
    }

    /*
     ** Extra options.
     */
    extra_ram = 0;
    if (argv[c][0] == '-' && tolower(argv[c][1]) == 'r' && tolower(argv[c][2]) == 'a' &&
        tolower(argv[c][3]) == 'm' && argv[c][4] == '1' && argv[c][5] == '6' &&
        argv[c][6] == '\0') {
        c++;
        if (machine == MSX || machine == MSX2) {
            extra_ram = 8192;
        } else if (machine == PENCIL) {
            extra_ram = 16384;
        } else {
            fprintf(stderr, "-ram16 option only applies to MSX/MSX2/Pencil II.\n");
            exit(EXIT_FAILURE + 1);
        }
    }

    base_ram = consoles[machine].base_ram;
    memory_size = consoles[machine].memory_size;
    stack = consoles[machine].stack;

    /* Convert Pencil II into a Colecovision */
    if (machine == PENCIL) {
        machine = COLECOVISION;
        target = CPU_Z80;
        pencil = 1;
    } else {
        pencil = 0;
    }
    
    /* Convert Game Gear into a SMS */
    if (machine == GAMEGEAR) {
        machine = SMS;
        target = CPU_Z80;
        game_gear = 1;
    } else {
        game_gear = 0;
        
    }
    bytes_used = 0;

    bank_konami = 0;
    if (argv[c][0] == '-' && tolower(argv[c][1]) == 'k' && tolower(argv[c][2]) == 'o' &&
        tolower(argv[c][3]) == 'n' && tolower(argv[c][4]) == 'a' && tolower(argv[c][5]) == 'm' && tolower(argv[c][6]) == 'i' &&
        argv[c][7] == '\0') {
        c++;
        if (machine == MSX || machine == MSX2) {
            bank_konami = 1;
        } else {
            fprintf(stderr, "-konami option only applies to MSX/MSX2.\n");
            exit(EXIT_FAILURE + 1);
        }
    }
    cpm_option = 0;
    if (machine == EINSTEIN)
        cpm_option = 1;     /* Forced */
    if (argv[c][0] == '-' && tolower(argv[c][1]) == 'c' && tolower(argv[c][2]) == 'p' &&
        tolower(argv[c][3]) == 'm' && argv[c][4] == '\0') {
        c++;
        if (machine == MEMOTECH || machine == NABU) {
            cpm_option = 1;
        } else {
            fprintf(stderr, "-cpm option only applies to Memotech or NABU.\n");
            exit(EXIT_FAILURE + 1);
        }
    }
    small_rom = 0;
    if (argv[c][0] == '-' && tolower(argv[c][1]) == 'r' && tolower(argv[c][2]) == 'o' &&
        tolower(argv[c][3]) == 'm' && argv[c][4] == '1' && argv[c][5] == '6' &&
        argv[c][6] == '\0') {
        c++;
        if (machine == CREATIVISION) {
            small_rom = 1;
        } else {
            fprintf(stderr, "-rom16 option only applies to Creativision.\n");
            exit(EXIT_FAILURE + 1);
        }
    }

    /*
     ** Create machine constant
     */
    machine_constant = constant_add(consoles[machine].constant);;
    machine_constant->value = 1;

    /*
     ** Passed-in constants
     */
    while (argv[c][0] == '-' && tolower(argv[c][1]) == 'd') {
        int i = 1;
        char ch = 0;
        char *p = name;
        struct constant *d = NULL;
        
        while (1) {
            ch = argv[c][++i];
            if (ch == '\0')
                break;
            if (!isalnum(ch) && ch != '_' && ch != '#' && ch != '=') {
                fprintf(stderr, "%s name includes invalid characters.\n", argv[c]);
                exit(EXIT_FAILURE + 1);
            }
            if (ch == '=') {
                *p = '\0';
                d = constant_search(name);
                if (d != NULL) {
                    fprintf(stderr, "constant redefined %s\n", argv[c]);
                } else {
                    d = constant_add(name);
                    d->value = atoi(&argv[c][i + 1]);
                }
                break;
            } else {
                if (p < name + sizeof(name) - 1)
                    *p++ = toupper(ch);
            }
        }
        if (d == NULL) {
            fprintf(stderr, "%s missing assignment. Syntax: -DCONST=123 -D#BIGCONST=12345\n", argv[c]);
            exit(EXIT_FAILURE + 1);
        }
        c++;
    }

    /*
     ** Here is compiled the source code and generates a temporary assembler file.
     */
    strcpy(current_file, argv[c]);
    err_code = EXIT_SUCCESS;
    input = fopen(current_file, "r");
    if (input == NULL) {
        fprintf(stderr, "Couldn't open '%s' source file.\n", current_file);
        exit(EXIT_FAILURE + 1);
    }
    c++;

    output = fopen(TEMPORARY_ASSEMBLER, "w");
    if (output == NULL) {
        fprintf(stderr, "Couldn't open '%s' temporary file.\n", TEMPORARY_ASSEMBLER);
        exit(EXIT_FAILURE + 1);
    }
    bank_switching = 0;
    option_explicit = 0;
    option_warnings = 1;
    inside_proc = NULL;
    frame_drive = NULL;
    line_drive = NULL;
    pause_drive = NULL;

    current_chrrom = -1;  /* Only NES */
    chrrom_pointer = 0;   /* Only NES */
    chrrom_size = 0;  /* Only NES */
    chrrom_data = NULL;   /* Only NES */
    nes_nametable = 0;  /* Only NES */

    memset(&module, 0, sizeof(module)); /* No modules used, yet */
    
    compile_basic();
    if (loops != NULL)
        emit_error("End of source with control block still open");
    else if (inside_proc) {
        emit_warning("End of source without ending PROCEDURE");
        if (!last_is_return)
            generic_return();
        inside_proc = 0;
        last_is_return = 0;
    }
    if (bank_switching)
        bank_finish();
    fclose(input);
    fclose(output);
    
    /*
     ** Now build the real output (prologue + compiled program + epilogue)
     */
    output = fopen(argv[c], "w");
    if (output == NULL) {
        fprintf(stderr, "Couldn't open '%s' output file.\n", argv[2]);
        exit(EXIT_FAILURE + 1);
    }
    c++;
    
    if (c < argc) {
        strcpy(library_path, argv[c]);
        c++;
	}
#ifdef _WIN32
	if (strlen(library_path) > 0 && library_path[strlen(library_path) - 1] != '\\')
		strcat(library_path, "\\");
#else
	if (strlen(library_path) > 0 && library_path[strlen(library_path) - 1] != '/')
		strcat(library_path, "/");
#endif
    
    hex = '$';
    if (target == CPU_9900) {
        /* Texas Instruments is a free spirit... */
        hex = '>';
    }
    
    fprintf(output, "\t; CVBasic compiler " VERSION "\n");
    fprintf(output, "\t; Command: ");
    for (c = 0; c < argc; c++) {
        char *b;
        
        b = strchr(argv[c], ' ');
        if (b != NULL)
            fprintf(output, "\"%s\" ", argv[c]);
        else
            fprintf(output, "%s ", argv[c]);
    }
    fprintf(output, "\n");
    
    fprintf(output, "\t; Created: %s\n", asctime(date));
    fprintf(output, "COLECO:\tequ %d\n",
            (machine == COLECOVISION || machine == COLECOVISION_SGM) ? 1 : 0);
    fprintf(output, "SG1000:\tequ %d\n", (machine == SG1000) ? 1 : 0);
    if (machine == MSX)
        c = 1;
    else if (machine == MSX2)
        c = 2;
    else
        c = 0;
    fprintf(output, "MSX:\tequ %d\n", c);
    if (c) {
        fprintf(output, "KONAMI:\tequ %d\n", bank_konami);
    }
    fprintf(output, "FM_SUPPORT:\tequ %d\n", option_fm);
    fprintf(output, "SGM:\tequ %d\n", (machine == COLECOVISION_SGM) ? 1 : 0);
    fprintf(output, "SVI:\tequ %d\n", (machine == SVI) ? 1 : 0);
    fprintf(output, "SORD:\tequ %d\n", (machine == SORD) ? 1 : 0);
    fprintf(output, "MEMOTECH:\tequ %d\n", (machine == MEMOTECH) ? 1 : 0);
    fprintf(output, "EINSTEIN:\tequ %d\n", (machine == EINSTEIN) ? 1 : 0);
    fprintf(output, "CPM:\tequ %d\n", cpm_option);
    fprintf(output, "PENCIL:\tequ %d\n", pencil);
    fprintf(output, "PV2000:\tequ %d\n", (machine == PV2000) ? 1 : 0);
    fprintf(output, "TI99:\tequ %d\n", (machine == TI994A) ? 1 : 0);
    fprintf(output, "NABU:\tequ %d\n", (machine == NABU) ? 1 : 0);
    fprintf(output, "SMS:\tequ %d\n", (machine == SMS) ? 1 : 0);
    fprintf(output, "GAMEGEAR:\tequ %d\n", (game_gear == 1) ? 1 : 0);
    if (machine == NES) {
        if (bank_switching)
            fprintf(output, "NES_PRG_BANKS:\tequ %d\t; Each one 16K.\n", bank_rom_size / 16);
        else
            fprintf(output, "NES_PRG_BANKS:\tequ 2\t; Each one 16K.\n");
        fprintf(output, "NES_CHR_BANKS:\tequ %d\t; Each one 4K.\n", chrrom_size);
        fprintf(output, "NES_NAMETABLE:\tequ %d\n", (nes_nametable & 1) | ((nes_nametable & 2) << 2));
    }
    fprintf(output, "\n");
    fprintf(output, "CVBASIC_MUSIC_PLAYER:\tequ %d\n", music_used);
    fprintf(output, "CVBASIC_COMPRESSION:\tequ %d\n", compression_used);
    fprintf(output, "CVBASIC_BANK_SWITCHING:\tequ %d\n", bank_switching);
    fprintf(output, "CVBASIC_BANK_ROM_SIZE:\tequ %d\n", bank_rom_size);
    fprintf(output, "COLECO_SPINNER:\tequ %d\n", spinner_used);
    fprintf(output, "\n");
    fprintf(output, "BASE_RAM:\tequ %c%04x\t; Base of RAM\n", hex, base_ram - extra_ram);
    fprintf(output, "RAM_SIZE:\tequ %c%04x\t; RAM size\n", hex, memory_size + extra_ram);
    if ((machine == MEMOTECH || machine == EINSTEIN) && cpm_option != 0)
        fprintf(output, "STACK:\tequ %c%04x\t; Base stack pointer\n", hex, 0xe000);
    else
        fprintf(output, "STACK:\tequ %c%04x\t; Base stack pointer\n", hex, stack);
    fprintf(output, "VDP:\tequ %c%02x\t; VDP port (write)\n", hex, consoles[machine].vdp_port_write);
    fprintf(output, "VDPR:\tequ %c%02x\t; VDP port (read)\n", hex, consoles[machine].vdp_port_read);
    if (machine != TI994A) {
        fprintf(output, "PSG:\tequ %c%02x\t; PSG port (write)\n", hex, consoles[machine].psg_port);
    }
    if (machine == CREATIVISION) {
        fprintf(output, "SMALL_ROM:\tequ %d\n", small_rom);
    }
    
    fprintf(output, "\t; Used modules.\n");
    fprintf(output, "MODULE_SN76489:\tequ %d\n", module.sn76489);
    fprintf(output, "MODULE_KEYPAD:\tequ %d\n", module.keypad);
    fprintf(output, "MODULE_MUL16:\tequ %d\n", module._mul16);
    fprintf(output, "MODULE_DIV16:\tequ %d\n", module._div16);
    fprintf(output, "MODULE_DIV16S:\tequ %d\n", module._div16s);
    fprintf(output, "MODULE_MOD16S:\tequ %d\n", module._mod16s);
    fprintf(output, "MODULE_SGN16:\tequ %d\n", module._sgn16);
    fprintf(output, "MODULE_RANDOM:\tequ %d\n", module.random);
    fprintf(output, "MODULE_MODE_1:\tequ %d\n", module.mode_1);
    fprintf(output, "MODULE_MODE_2:\tequ %d\n", module.mode_2);
    fprintf(output, "MODULE_PRINT_NUMBER:\tequ %d\n", module.print_number);
    fprintf(output, "MODULE_PRINT_CHAR:\tequ %d\n", module.print_char);
    fprintf(output, "MODULE_CPYBLK:\tequ %d\n", module.cpyblk);
    fprintf(output, "MODULE_DEFINE_CHAR:\tequ %d\n", module.define_char);
    fprintf(output, "MODULE_DEFINE_COLOR:\tequ %d\n", module.define_color);
    fprintf(output, "MODULE_DEFINE_SPRITE:\tequ %d\n", module.define_sprite);
    fprintf(output, "MODULE_UPDATE_SPRITE:\tequ %d\n", module.update_sprite);

    fprintf(output, "\n");
    if (bank_switching) {
        if (machine == COLECOVISION || machine == COLECOVISION_SGM) {
            fprintf(output, "\tforg $%05x\n", bank_rom_size * 0x0400 - 0x4000);
        } else if (machine == TI994A) {
            /* nothing to output here - it's all in the prologue */
        } else {
            fprintf(output, "\tforg $00000\n");
        }
    }
    strcpy(path, library_path);
    if (target == CPU_6502 && machine == CREATIVISION)
        strcat(path, "cvbasic_6502_prologue.asm");
    else if (target == CPU_6502 && machine == NES)
        strcat(path, "cvbasic_nes_prologue.asm");
    else if (target == CPU_9900)
        strcat(path, "cvbasic_9900_prologue.asm");
    else
        strcat(path, "cvbasic_prologue.asm");
    prologue = fopen(path, "r");
    if (prologue == NULL) {
        fprintf(stderr, "Unable to open '%s'.\n", path);
        exit(EXIT_FAILURE + 1);
    }
    while (fgets(line, sizeof(line) - 1, prologue)) {
        p = line;
        while (*p && isspace(*p))
            p++;
        if (memcmp(p, ";CVBASIC MARK DON'T CHANGE", 26) == 0) {  /* Location to replace */
            if (frame_drive != NULL) {
                if (target == CPU_6502)
                    fprintf(output, "\tJSR " LABEL_PREFIX "%s\n", frame_drive->name);
                else if (target == CPU_9900) {
                    /* To call compiled code, we need the stack pointer and we need to jsr it */
                    fprintf(output, "\tmov @>8314,r10\n");
                    fprintf(output, "\tbl @jsr\n");
                    strcpy(assigned, frame_drive->name);
                    if (target == CPU_9900) {
                        char *p = assigned;
                        
                        while (*p) {
                            if (*p == '#')
                                *p = '_';
                            p++;
                        }
                    }
                    fprintf(output, "\tdata " LABEL_PREFIX "%s\n", assigned);
                }
                else
                    fprintf(output, "\tCALL " LABEL_PREFIX "%s\n", frame_drive->name);
            }
        } else if (memcmp(p, ";CVBASIC MARK 2 DON'T CHANGE", 28) == 0) {    /* Location to replace */
            if (line_drive != NULL) {
                fprintf(output, "\tCALL " LABEL_PREFIX "%s\n", line_drive->name);
            }
        } else if (memcmp(p, ";CVBASIC MARK 3 DON'T CHANGE", 28) == 0) {    /* Location to replace */
            if (pause_drive != NULL) {
                fprintf(output, "\tCALL " LABEL_PREFIX "%s\n", pause_drive->name);
            }
        } else {
            fputs(line, output);
        }
    }
    fclose(prologue);
    
    if (target == CPU_6502) {
        bytes_used = process_variables(base_ram);
    }
    
    input = fopen(TEMPORARY_ASSEMBLER, "r");
    if (input == NULL) {
        fprintf(stderr, "Unable to reopen '%s'.\n", TEMPORARY_ASSEMBLER);
        exit(EXIT_FAILURE + 1);
    }
    while (fgets(line, sizeof(line) - 1, input)) {
        fputs(line, output);
    }
    fclose(input);
    remove(TEMPORARY_ASSEMBLER);
    
    strcpy(path, library_path);
    if (target == CPU_6502 && machine == CREATIVISION)
        strcat(path, "cvbasic_6502_epilogue.asm");
    else if (target == CPU_6502 && machine == NES)
        strcat(path, "cvbasic_nes_epilogue.asm");
    else if (target == CPU_9900)
        strcat(path, "cvbasic_9900_epilogue.asm");
    else
        strcat(path, "cvbasic_epilogue.asm");
    prologue = fopen(path, "r");
    if (prologue == NULL) {
        fprintf(stderr, "Unable to open '%s'.\n", path);
        exit(EXIT_FAILURE + 1);
    }
    while (fgets(line, sizeof(line) - 1, prologue)) {
        fputs(line, output);
    }
    fclose(prologue);
    
    if (target == CPU_Z80 || target == CPU_9900) {
        bytes_used = process_variables(base_ram);
    }
    
    /*
     ** NES CHRROM output
     */
    if (machine == NES) {
        if (bank_switching) {
            if (chrrom_size > 4) {
                fprintf(stderr, "ERROR: More than 4 CHRROM pages for bank-switched cartridge.\n");
            }
            if (bank_rom_size == 256) {
                fprintf(output, "\nFORG $34010\n");
            } else {
                fprintf(output, "\nFORG $74010\n");
            }
            fprintf(output, "\nORG $8000\n");
        }
        fprintf(output, "\n; CHR data\n");
        for (c = 0; c < chrrom_size * CHRROM_PAGE; c += 8) {
            fprintf(output, "\tdb $%02x,$%02x,$%02x,$%02x,$%02x,$%02x,$%02x,$%02x\n",
                    chrrom_data[c], chrrom_data[c + 1],
                    chrrom_data[c + 2], chrrom_data[c + 3],
                    chrrom_data[c + 4], chrrom_data[c + 5],
                    chrrom_data[c + 6], chrrom_data[c + 7]);
        }
        free(chrrom_data);
    }
    fclose(output);
    
    /*
     ** Final reports
     */
    if (machine == MEMOTECH || machine == EINSTEIN || machine == NABU) {
        fprintf(stderr, "%d RAM bytes used for variables.\n", bytes_used);
    } else {
        available_bytes = memory_size + extra_ram;
        if (machine == SORD)    /* Because stack is set apart */
            available_bytes -= (music_used ? 33 : 0) + 146;
        else if (machine != COLECOVISION_SGM)
            available_bytes -= 64 +                    /* Stack requirements */
            (music_used ? 33 : 0) +     /* Music player requirements */
            146;                    /* Support variables */
        if (bytes_used > available_bytes) {
            fprintf(stderr, "ERROR: ");
            err_code = EXIT_FAILURE;
        }
        fprintf(stderr, "%d RAM bytes used of %d bytes available.\n", bytes_used, available_bytes);
    }
    if (machine == COLECOVISION && pencil != 0)
        machine = PENCIL;
    if (machine == SMS && game_gear != 0)
        machine = GAMEGEAR;
    fprintf(stderr, "Compilation finished for %s.\n\n", consoles[machine].canonical);
    exit(err_code);
}

