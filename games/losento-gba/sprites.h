#ifndef SPRITES_H
#define SPRITES_H

#include "gba_regs.h"

/* Background Tile IDs (Charblock 0) */
enum {
    T_EMPTY      = 0,
    T_GRASS_TOP  = 1,
    T_DIRT       = 2,
    T_BRICK      = 3,
    T_QBLOCK     = 4,
    T_QUSED      = 5,
    T_WOOD       = 6,
    T_STONE      = 7,
    T_CLOUD_L    = 8,
    T_CLOUD_M    = 9,
    T_CLOUD_R    = 10,
    T_FLAG_POLE  = 11,
    T_FLAG_TOP   = 12,
    T_STAR_BG    = 13,
    T_HILL_L     = 14,
    T_HILL_R     = 15,
    T_HILL_FILL  = 16,
    T_FONT_START = 32   /* 32..67: 0-9 (32..41), A-Z (42..67), symbols (68..74) */
};

/* Sprite Base Tile IDs (16x16 = 4 tiles each in 1D mapping) */
enum {
    SP_LOSENTO_IDLE = 0,
    SP_LOSENTO_WALK = 4,
    SP_LOSENTO_JUMP = 8,
    SP_LADYBUG_1    = 12,
    SP_LADYBUG_2    = 16,
    SP_BEETLE_1     = 20,
    SP_BEETLE_2     = 24,
    SP_BIRD_1       = 28,
    SP_BIRD_2       = 32,
    SP_APPLE_GREEN  = 36,
    SP_APPLE_RED    = 40,
    SP_STAR         = 44,
    SP_FIREBALL     = 48
};

/* Sprite Palette Banks */
enum {
    PAL_LOSENTO_NORM  = 0,
    PAL_LOSENTO_GREEN = 1,
    PAL_LOSENTO_RED   = 2,
    PAL_LADYBUG       = 3,
    PAL_BEETLE        = 4,
    PAL_BIRD          = 5,
    PAL_GREEN_APPLE   = 6,
    PAL_RED_APPLE     = 7
};

static inline u8 hex_val(char c) {
    if (c == '.' || c == ' ') return 0;
    if (c >= '0' && c <= '9') return (u8)(c - '0');
    if (c >= 'A' && c <= 'F') return (u8)(c - 'A' + 10);
    if (c >= 'a' && c <= 'f') return (u8)(c - 'a' + 10);
    return 0;
}

/* Write one 8x8 4bpp tile (8 strings of 8 hex chars) to VRAM u32 pointer */
static void load_tile8(volatile u32 *vram, int tile_id, const char *rows[8]) {
    volatile u32 *dst = vram + tile_id * 8;
    for (int y = 0; y < 8; y++) {
        u32 word = 0;
        const char *r = rows[y];
        for (int x = 0; x < 8; x++) {
            word |= ((u32)hex_val(r[x])) << (x * 4);
        }
        dst[y] = word;
    }
}

/* Write one 16x16 4bpp sprite (16 strings of 16 hex chars) in 1D OBJ layout: TL, TR, BL, BR */
static void load_sprite16(volatile u32 *vram, int base_tile, const char *rows[16]) {
    for (int ty = 0; ty < 2; ty++) {
        for (int tx = 0; tx < 2; tx++) {
            volatile u32 *dst = vram + (base_tile + ty * 2 + tx) * 8;
            for (int y = 0; y < 8; y++) {
                u32 word = 0;
                const char *r = rows[ty * 8 + y] + tx * 8;
                for (int x = 0; x < 8; x++) {
                    word |= ((u32)hex_val(r[x])) << (x * 4);
                }
                dst[y] = word;
            }
        }
    }
}

/* Minimal crisp 5x7 uppercase pixel font (rows packed into 5-bit values) */
static const u8 FONT_5x7[][7] = {
    /* 0..9 */
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* 0 */
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* 1 */
    {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, /* 2 */
    {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}, /* 3 */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* 4 */
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* 5 */
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* 6 */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* 8 */
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, /* 9 */
    /* A..Z */
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, /* A */
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, /* B */
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, /* C */
    {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, /* D */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, /* E */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, /* F */
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, /* G */
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, /* H */
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, /* I */
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, /* J */
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, /* K */
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, /* L */
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, /* M */
    {0x11,0x19,0x15,0x13,0x11,0x11,0x11}, /* N */
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, /* O */
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, /* P */
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, /* Q */
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, /* R */
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, /* S */
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, /* T */
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, /* U */
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, /* V */
    {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, /* W */
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, /* X */
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, /* Y */
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, /* Z */
    /* Symbols: 36='!', 37='-', 38=':', 39='*', 40='@'(heart) */
    {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, /* ! */
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, /* - */
    {0x00,0x04,0x00,0x00,0x04,0x00,0x00}, /* : */
    {0x04,0x15,0x0E,0x1F,0x0E,0x15,0x04}, /* * */
    {0x0A,0x1F,0x1F,0x1F,0x0E,0x04,0x00}, /* @ heart */
};

static int char_to_tile(char c) {
    if (c >= '0' && c <= '9') return T_FONT_START + (c - '0');
    if (c >= 'A' && c <= 'Z') return T_FONT_START + 10 + (c - 'A');
    if (c >= 'a' && c <= 'z') return T_FONT_START + 10 + (c - 'a');
    if (c == '!') return T_FONT_START + 36;
    if (c == '-') return T_FONT_START + 37;
    if (c == ':') return T_FONT_START + 38;
    if (c == '*') return T_FONT_START + 39;
    if (c == '@') return T_FONT_START + 40;
    return T_EMPTY;
}

static void load_font_tiles(volatile u32 *bg_vram) {
    int count = (int)(sizeof(FONT_5x7) / sizeof(FONT_5x7[0]));
    for (int i = 0; i < count; i++) {
        volatile u32 *dst = bg_vram + (T_FONT_START + i) * 8;
        for (int y = 0; y < 8; y++) {
            u32 word = 0;
            u8 bits = (y < 7) ? FONT_5x7[i][y] : 0;
            for (int x = 0; x < 5; x++) {
                if (bits & (1 << (4 - x))) {
                    word |= (2u << ((x + 1) * 4));
                } else if (y > 0 && ((FONT_5x7[i][y - 1]) & (1 << (4 - x)))) {
                    /* subtle dark drop shadow */
                    word |= (1u << ((x + 1) * 4));
                }
            }
            dst[y] = word;
        }
    }
}

static void load_all_graphics(void) {
    volatile u32 *bg = CHARBLOCK_U32(0);
    volatile u32 *obj = OBJ_CHARBLOCK_U32;

    /* Clear tile 0 (transparent) */
    for (int i = 0; i < 8; i++) bg[i] = 0;

    static const char *grass_top[8] = {
        "12222221",
        "22232222",
        "22322232",
        "33133133",
        "44644454",
        "45446445",
        "44454444",
        "54445464"
    };
    static const char *dirt[8] = {
        "44644544",
        "45444464",
        "44454444",
        "54444545",
        "44644444",
        "44445464",
        "64544444",
        "44445445"
    };
    static const char *brick[8] = {
        "99999991",
        "77777771",
        "77787771",
        "11111111",
        "99919999",
        "77717777",
        "78717787",
        "11111111"
    };
    static const char *qblock[8] = {
        "1AAAAAA1",
        "A1FFFF1B",
        "A1F11F1B",
        "A1111F1B",
        "A111F11B",
        "A111111B",
        "A111F11B",
        "1BBBBBB1"
    };
    static const char *qused[8] = {
        "15555551",
        "58888885",
        "58444485",
        "58444485",
        "58444485",
        "58444485",
        "58888885",
        "15555551"
    };
    static const char *wood[8] = {
        "19999991",
        "97777778",
        "11111111",
        "77877778",
        "77778777",
        "11111111",
        "97777778",
        "18888881"
    };
    static const char *stone[8] = {
        "16666661",
        "64444451",
        "64454451",
        "15555551",
        "16616661",
        "64514451",
        "64414551",
        "15515551"
    };
    static const char *cloud_l[8] = {
        "........",
        ".....CCC",
        "...CCCCC",
        "..CCCCCC",
        ".CCCCCCC",
        ".DDDDCCC",
        "..DDDDDD",
        "........"
    };
    static const char *cloud_m[8] = {
        "..CCCC..",
        ".CCCCCC.",
        "CCCCCCCC",
        "CCCCCCCC",
        "CCCCCCCC",
        "CCCCCCCC",
        "DDDDDDDD",
        "........"
    };
    static const char *cloud_r[8] = {
        "........",
        "CCC.....",
        "CCCCC...",
        "CCCCCC..",
        "CCCCCCC.",
        "CCCDDDD.",
        "DDDDDD..",
        "........"
    };
    static const char *flag_pole[8] = {
        "...1F...",
        "...1F...",
        "...1F...",
        "...1F...",
        "...1F...",
        "...1F...",
        "...1F...",
        "...1F..."
    };
    static const char *flag_top[8] = {
        "...1EE..",
        "...1EEEE",
        "...1EEFE",
        "...1EEEE",
        "...1EE..",
        "...1F...",
        "...1F...",
        "...1F..."
    };
    static const char *star_bg[8] = {
        "........",
        "...F....",
        "...F....",
        ".FFAFF..",
        "...F....",
        "...F....",
        "........",
        "........"
    };
    static const char *hill_l[8] = {
        ".......D",
        "......DD",
        ".....DDD",
        "....DDDD",
        "...DDDDD",
        "..DDDDDD",
        ".DDDDDDD",
        "DDDDDDDD"
    };
    static const char *hill_r[8] = {
        "D.......",
        "DD......",
        "DDD.....",
        "DDDD....",
        "DDDDD...",
        "DDDDDD..",
        "DDDDDDD.",
        "DDDDDDDD"
    };
    static const char *hill_fill[8] = {
        "DDDDDDDD",
        "DDDDDDDD",
        "DDDDDDDD",
        "DDDDDDDD",
        "DDDDDDDD",
        "DDDDDDDD",
        "DDDDDDDD",
        "DDDDDDDD"
    };

    load_tile8(bg, T_GRASS_TOP, grass_top);
    load_tile8(bg, T_DIRT, dirt);
    load_tile8(bg, T_BRICK, brick);
    load_tile8(bg, T_QBLOCK, qblock);
    load_tile8(bg, T_QUSED, qused);
    load_tile8(bg, T_WOOD, wood);
    load_tile8(bg, T_STONE, stone);
    load_tile8(bg, T_CLOUD_L, cloud_l);
    load_tile8(bg, T_CLOUD_M, cloud_m);
    load_tile8(bg, T_CLOUD_R, cloud_r);
    load_tile8(bg, T_FLAG_POLE, flag_pole);
    load_tile8(bg, T_FLAG_TOP, flag_top);
    load_tile8(bg, T_STAR_BG, star_bg);
    load_tile8(bg, T_HILL_L, hill_l);
    load_tile8(bg, T_HILL_R, hill_r);
    load_tile8(bg, T_HILL_FILL, hill_fill);
    load_font_tiles(bg);

    /* ---------- 16x16 OAM SPRITES ---------- */
    /* Losento palette indices: 1=outline, 2=cap/tunic main, 3=tunic dark, 4=skin, 5=hair/boots, 6=gold trim, 7=white eye */
    static const char *losento_idle[16] = {
        ".....111111.....",
        "....12222221....",
        "...1226666221...",
        "...1555555551...",
        "...1544441441...",
        "...1544447441...",
        "....14444441....",
        "....12266221....",
        "...1222222221...",
        "..142226622241..",
        "...1233333321...",
        "....13333331....",
        "....13311331....",
        "....155..551....",
        "...1555..5551...",
        "...1111..1111..."
    };
    static const char *losento_walk[16] = {
        ".....111111.....",
        "....12222221....",
        "...1226666221...",
        "...1555555551...",
        "...1544441441...",
        "...1544447441...",
        "....14444441....",
        "....12266221....",
        "...1222222221...",
        "..142226622241..",
        "...1233333321...",
        "...1333113331...",
        "..15531..13551..",
        "..1551....1551..",
        "..111......111..",
        "................"
    };
    static const char *losento_jump[16] = {
        ".....111111..1..",
        "....12222221141.",
        "...12266662221..",
        "...1555555551...",
        "...1544441441...",
        "...1544447441...",
        "....14444441....",
        "..1122662221....",
        ".14222222221....",
        "..1123366331....",
        "....13333331....",
        "...1331..1331...",
        "..1551....1551..",
        "..111......111..",
        "................",
        "................"
    };

    /* Ladybug (دعسوقة): 1=black outline/head/spots, 2=scarlet shell, 3=dark red, 4=white shine */
    static const char *ladybug_1[16] = {
        "................",
        "................",
        "................",
        "................",
        "................",
        ".....111111.....",
        "...1122422211...",
        "..122112211221..",
        ".11221122112211.",
        ".11122222221111.",
        "1111333113331111",
        "1411133333311111",
        ".11111111111111.",
        "..1.11....11.1..",
        "..1..1....1..1..",
        "................"
    };
    static const char *ladybug_2[16] = {
        "................",
        "................",
        "................",
        "................",
        "................",
        ".....111111.....",
        "...1122422211...",
        "..122112211221..",
        ".11221122112211.",
        ".11122222221111.",
        "1111333113331111",
        "1411133333311111",
        ".11111111111111.",
        "...1.11..11.1...",
        "..1...1..1...1..",
        "................"
    };

    /* Small Beetle (خنفساء صغيرة): 1=black outline/legs, 2=indigo shell, 3=cyan sheen, 4=orange eye/horn */
    static const char *beetle_1[16] = {
        "................",
        "................",
        "................",
        "................",
        "................",
        "..1..111111.....",
        ".141122332211...",
        "..112222222221..",
        ".1141222222221..",
        ".1111223222221..",
        ".1111222222221..",
        "..11111111111...",
        "..1..1..1..1....",
        ".1...1..1...1...",
        "................",
        "................"
    };
    static const char *beetle_2[16] = {
        "................",
        "................",
        "................",
        "................",
        "................",
        "..1..111111.....",
        ".141122332211...",
        "..112222222221..",
        ".1141222222221..",
        ".1111223222221..",
        ".1111222222221..",
        "..11111111111...",
        "...1..1..1..1...",
        "...1..1..1..1...",
        "................",
        "................"
    };

    /* Bird (عصفور): 1=outline, 2=yellow body, 3=orange beak/feet, 4=white wing, 5=teal tail */
    static const char *bird_1[16] = {
        "................",
        ".....1111.......",
        "....122221......",
        "...12214221.....",
        "..132222221.....",
        ".133222222211...",
        "..112444422551..",
        "...12444442251..",
        "...1224442211...",
        "....1222221.....",
        ".....11111......",
        "......3.3.......",
        "................",
        "................",
        "................",
        "................"
    };
    static const char *bird_2[16] = {
        "................",
        "................",
        ".....1111.......",
        "....122221..11..",
        "...122142211441.",
        "..1322222224441.",
        ".1332222222211..",
        "..112222222551..",
        "...12222222251..",
        "....122222111...",
        ".....11111......",
        "......3.3.......",
        "................",
        "................",
        "................",
        "................"
    };

    /* Apple (shared crisp shape for Green & Red palettes): 1=outline, 2=main apple, 3=shade, 4=highlight, 5=leaf green, 6=stem brown */
    static const char *apple_shape[16] = {
        "................",
        ".......161551...",
        ".......165551...",
        "....111161111...",
        "...12222222221..",
        "..1244222222221.",
        "..1242222222221.",
        "..1222222222231.",
        "..1222222222331.",
        "..1222222222331.",
        "...12222222331..",
        "...13222223331..",
        "....133333331...",
        ".....111.111....",
        "................",
        "................"
    };

    /* Golden Star collectible: 1=outline, 2=gold, 3=amber shade, 4=bright shine */
    static const char *star_shape[16] = {
        "................",
        ".......11.......",
        "......1241......",
        "......1241......",
        "..111112411111..",
        ".12444422222331.",
        "..122222222331..",
        "...1222222331...",
        "...1222222331...",
        "..122211113331..",
        "..1231....1331..",
        ".1331......1331.",
        ".111........111.",
        "................",
        "................",
        "................"
    };

    /* Energy Fireball: 1=crimson rim, 2=orange glow, 3=bright gold, 4=white core */
    static const char *fireball_shape[16] = {
        "................",
        "................",
        "................",
        "......1111......",
        "....11222211....",
        "...1223333221...",
        "...1233443321...",
        "...1234444321...",
        "...1233443321...",
        "...1223333221...",
        "....11222211....",
        "......1111......",
        "................",
        "................",
        "................",
        "................"
    };

    load_sprite16(obj, SP_LOSENTO_IDLE, losento_idle);
    load_sprite16(obj, SP_LOSENTO_WALK, losento_walk);
    load_sprite16(obj, SP_LOSENTO_JUMP, losento_jump);
    load_sprite16(obj, SP_LADYBUG_1, ladybug_1);
    load_sprite16(obj, SP_LADYBUG_2, ladybug_2);
    load_sprite16(obj, SP_BEETLE_1, beetle_1);
    load_sprite16(obj, SP_BEETLE_2, beetle_2);
    load_sprite16(obj, SP_BIRD_1, bird_1);
    load_sprite16(obj, SP_BIRD_2, bird_2);
    load_sprite16(obj, SP_APPLE_GREEN, apple_shape);
    load_sprite16(obj, SP_APPLE_RED, apple_shape);
    load_sprite16(obj, SP_STAR, star_shape);
    load_sprite16(obj, SP_FIREBALL, fireball_shape);

    /* Object Palettes */
    /* Bank 0: Losento Normal (cobalt tunic, amber gold trim) */
    OBJ_PALETTE[0 * 16 + 1] = RGB15(3, 2, 2);
    OBJ_PALETTE[0 * 16 + 2] = RGB15(6, 14, 27);
    OBJ_PALETTE[0 * 16 + 3] = RGB15(3, 8, 18);
    OBJ_PALETTE[0 * 16 + 4] = RGB15(30, 22, 16);
    OBJ_PALETTE[0 * 16 + 5] = RGB15(14, 7, 3);
    OBJ_PALETTE[0 * 16 + 6] = RGB15(30, 22, 6);
    OBJ_PALETTE[0 * 16 + 7] = RGB15(31, 31, 31);

    /* Bank 1: Losento Green Apple Power (emerald + lime trim) */
    OBJ_PALETTE[1 * 16 + 1] = RGB15(2, 5, 2);
    OBJ_PALETTE[1 * 16 + 2] = RGB15(5, 24, 10);
    OBJ_PALETTE[1 * 16 + 3] = RGB15(2, 14, 5);
    OBJ_PALETTE[1 * 16 + 4] = RGB15(30, 23, 17);
    OBJ_PALETTE[1 * 16 + 5] = RGB15(11, 6, 3);
    OBJ_PALETTE[1 * 16 + 6] = RGB15(24, 31, 10);
    OBJ_PALETTE[1 * 16 + 7] = RGB15(31, 31, 31);

    /* Bank 2: Losento Red Apple Power (crimson + radiant gold) */
    OBJ_PALETTE[2 * 16 + 1] = RGB15(5, 1, 1);
    OBJ_PALETTE[2 * 16 + 2] = RGB15(29, 6, 5);
    OBJ_PALETTE[2 * 16 + 3] = RGB15(18, 2, 2);
    OBJ_PALETTE[2 * 16 + 4] = RGB15(31, 24, 18);
    OBJ_PALETTE[2 * 16 + 5] = RGB15(12, 4, 2);
    OBJ_PALETTE[2 * 16 + 6] = RGB15(31, 27, 8);
    OBJ_PALETTE[2 * 16 + 7] = RGB15(31, 31, 31);

    /* Bank 3: Ladybug */
    OBJ_PALETTE[3 * 16 + 1] = RGB15(2, 2, 2);
    OBJ_PALETTE[3 * 16 + 2] = RGB15(29, 4, 4);
    OBJ_PALETTE[3 * 16 + 3] = RGB15(18, 2, 2);
    OBJ_PALETTE[3 * 16 + 4] = RGB15(31, 28, 26);

    /* Bank 4: Small Beetle */
    OBJ_PALETTE[4 * 16 + 1] = RGB15(2, 2, 4);
    OBJ_PALETTE[4 * 16 + 2] = RGB15(9, 7, 24);
    OBJ_PALETTE[4 * 16 + 3] = RGB15(12, 26, 30);
    OBJ_PALETTE[4 * 16 + 4] = RGB15(30, 18, 4);

    /* Bank 5: Bird */
    OBJ_PALETTE[5 * 16 + 1] = RGB15(3, 2, 2);
    OBJ_PALETTE[5 * 16 + 2] = RGB15(31, 26, 6);
    OBJ_PALETTE[5 * 16 + 3] = RGB15(30, 12, 3);
    OBJ_PALETTE[5 * 16 + 4] = RGB15(31, 31, 30);
    OBJ_PALETTE[5 * 16 + 5] = RGB15(6, 20, 24);

    /* Bank 6: Green Apple & Golden Star */
    OBJ_PALETTE[6 * 16 + 1] = RGB15(2, 4, 2);
    OBJ_PALETTE[6 * 16 + 2] = RGB15(8, 27, 7);
    OBJ_PALETTE[6 * 16 + 3] = RGB15(4, 17, 4);
    OBJ_PALETTE[6 * 16 + 4] = RGB15(24, 31, 18);
    OBJ_PALETTE[6 * 16 + 5] = RGB15(5, 22, 6);
    OBJ_PALETTE[6 * 16 + 6] = RGB15(15, 8, 3);

    /* Bank 7: Red Apple & Fireball */
    OBJ_PALETTE[7 * 16 + 1] = RGB15(5, 1, 1);
    OBJ_PALETTE[7 * 16 + 2] = RGB15(30, 5, 4);
    OBJ_PALETTE[7 * 16 + 3] = RGB15(20, 2, 2);
    OBJ_PALETTE[7 * 16 + 4] = RGB15(31, 28, 20);
    OBJ_PALETTE[7 * 16 + 5] = RGB15(6, 24, 6);
    OBJ_PALETTE[7 * 16 + 6] = RGB15(14, 8, 3);

    /* Bank 8: Golden Star */
    OBJ_PALETTE[8 * 16 + 1] = RGB15(10, 6, 1);
    OBJ_PALETTE[8 * 16 + 2] = RGB15(31, 25, 4);
    OBJ_PALETTE[8 * 16 + 3] = RGB15(24, 14, 2);
    OBJ_PALETTE[8 * 16 + 4] = RGB15(31, 31, 24);
}

#endif
