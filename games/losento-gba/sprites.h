#ifndef SPRITES_H
#define SPRITES_H

#include "gba_regs.h"

/* Background Tile IDs (Charblock 0, 0..63 art + 64..104 font) */
enum {
    T_EMPTY        = 0,
    /* Solid Terrain & Platforms */
    T_GRASS_TOP    = 1,
    T_GRASS_L      = 2,
    T_GRASS_R      = 3,
    T_DIRT         = 4,
    T_DIRT_DEEP    = 5,
    T_DIRT_L       = 6,
    T_DIRT_R       = 7,
    T_BRICK        = 8,
    T_QBLOCK       = 9,   /* Animated in VRAM */
    T_QUSED        = 10,
    T_WOOD         = 11,
    T_STONE        = 12,
    T_STONE_TOP    = 13,
    /* Non-Solid Level Props & Flag */
    T_FLAG_POLE    = 14,
    T_FLAG_TOP     = 15,  /* Animated in VRAM */
    T_BUSH_L       = 16,
    T_BUSH_M       = 17,
    T_BUSH_R       = 18,
    T_FLOWER_1     = 19,
    T_FLOWER_2     = 20,
    T_TUFT         = 21,
    T_FENCE        = 22,
    T_TORCH        = 23,  /* Animated in VRAM */
    /* BG2 Midground Parallax (BG Pal Bank 4) */
    T_HILL_L       = 24,
    T_HILL_R       = 25,
    T_HILL_FILL    = 26,
    T_HILL_TOP     = 27,
    T_TREE_BG_TOP  = 28,
    T_TREE_BG_TRK  = 29,
    T_CASTLE_WALL  = 30,
    T_CASTLE_WIN   = 31,
    /* BG3 Far Background Parallax (BG Pal Bank 5) */
    T_CLOUD_L      = 32,
    T_CLOUD_M      = 33,
    T_CLOUD_R      = 34,
    T_CLOUD_TL     = 35,
    T_CLOUD_TR     = 36,
    T_MTN_L        = 37,
    T_MTN_R        = 38,
    T_MTN_FILL     = 39,
    T_MTN_PEAK     = 40,
    T_STAR_BG      = 41,  /* Animated in VRAM */
    T_STAR_SM      = 42,
    T_MOON_TL      = 43,
    T_MOON_TR      = 44,
    T_MOON_BL      = 45,
    T_MOON_BR      = 46,
    /* HUD Accent Tile */
    T_HUD_BG       = 47,
    /* Crisp 5x7 Font */
    T_FONT_START   = 64
};

/* Sprite Base Tile IDs (1D OBJ mapping) */
enum {
    SP_LOSENTO_IDLE_1 = 0,   /* 16x16 (4 tiles) */
    SP_LOSENTO_IDLE_2 = 4,   /* 16x16 */
    SP_LOSENTO_WALK_1 = 8,   /* 16x16 */
    SP_LOSENTO_WALK_2 = 12,  /* 16x16 */
    SP_LOSENTO_WALK_3 = 16,  /* 16x16 */
    SP_LOSENTO_JUMP   = 20,  /* 16x16 */
    SP_LOSENTO_FALL   = 24,  /* 16x16 */
    SP_LADYBUG_1      = 28,  /* 16x16 */
    SP_LADYBUG_2      = 32,  /* 16x16 */
    SP_BEETLE_1       = 36,  /* 16x16 */
    SP_BEETLE_2       = 40,  /* 16x16 */
    SP_BIRD_1         = 44,  /* 16x16 */
    SP_BIRD_2         = 48,  /* 16x16 */
    SP_APPLE_GREEN    = 52,  /* 16x16 */
    SP_APPLE_RED      = 56,  /* 16x16 */
    SP_STAR_1         = 60,  /* 16x16 */
    SP_STAR_2         = 64,  /* 16x16 */
    SP_FIREBALL_1     = 68,  /* 16x16 */
    SP_FIREBALL_2     = 72,  /* 16x16 */
    SP_SHADOW         = 76,  /* 16x8 wide (2 tiles: 76..77) */
    SP_PART_SPARK     = 78,  /* 8x8 (1 tile) */
    SP_PART_DUST      = 79,  /* 8x8 (1 tile) */
    SP_PART_STAR      = 80   /* 8x8 (1 tile) */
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
    PAL_RED_APPLE     = 7,
    PAL_STAR          = 8,
    PAL_FX            = 9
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

/* Write one 16x8 4bpp wide sprite (8 strings of 16 hex chars) in 1D OBJ layout: L, R */
static void load_sprite16x8(volatile u32 *vram, int base_tile, const char *rows[8]) {
    for (int tx = 0; tx < 2; tx++) {
        volatile u32 *dst = vram + (base_tile + tx) * 8;
        for (int y = 0; y < 8; y++) {
            u32 word = 0;
            const char *r = rows[y] + tx * 8;
            for (int x = 0; x < 8; x++) {
                word |= ((u32)hex_val(r[x])) << (x * 4);
            }
            dst[y] = word;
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
                } else if ((y > 0 && ((FONT_5x7[i][y - 1]) & (1 << (4 - x)))) ||
                           (x > 0 && (bits & (1 << (5 - x))))) {
                    /* crisp drop shadow (down + right) */
                    word |= (1u << ((x + 1) * 4));
                }
            }
            dst[y] = word;
        }
    }
}

/* ======================== ANIMATED VRAM TILES ======================== */
static const char *QBLOCK_FRAMES[4][8] = {
    {
        "12333331",
        "34222245",
        "34133145",
        "34144145",
        "34443145",
        "34441145",
        "34441445",
        "16666661"
    },
    {
        "13233331",
        "34322345",
        "34133145",
        "34133145",
        "34432145",
        "34441145",
        "34441445",
        "16666661"
    },
    {
        "13332231",
        "45444345",
        "45144145",
        "45155145",
        "45554145",
        "45551145",
        "45551545",
        "16666661"
    },
    {
        "13322331",
        "34332345",
        "34122145",
        "34144145",
        "34443145",
        "34441145",
        "34441445",
        "16666661"
    }
};

static const char *FLAG_TOP_FRAMES[2][8] = {
    {
        "..1DD1..",
        "..1EDDD1",
        "..1EEFFE",
        "..1DDDD1",
        "..1F111.",
        "..1AB1..",
        "..1AB1..",
        "..1AB1.."
    },
    {
        "..1DD1..",
        "..1DDEE1",
        "..1DDFFE",
        "..1EEDD1",
        "..1FF11.",
        "..1AB1..",
        "..1AB1..",
        "..1AB1.."
    }
};

static const char *TORCH_FRAMES[2][8] = {
    {
        "...F....",
        "..EFE...",
        "..DFED..",
        "..DFFD..",
        "..1CC1..",
        "...CC...",
        "...C1...",
        "..1CC1.."
    },
    {
        "....F...",
        "...EFE..",
        "..DFFD..",
        "..EFED..",
        "..1CC1..",
        "...CC...",
        "...C1...",
        "..1CC1.."
    }
};

static const char *STAR_BG_FRAMES[2][8] = {
    {
        "........",
        "...B....",
        "...B....",
        ".CBBBC..",
        "...B....",
        "...B....",
        "........",
        "........"
    },
    {
        "........",
        "...C....",
        "..CBC...",
        ".CBBBC..",
        "..CBC...",
        "...C....",
        "........",
        "........"
    }
};

static void animate_bg_tiles(int frame) {
    volatile u32 *bg = CHARBLOCK_U32(0);
    static int last_q = -1;
    static int last_f = -1;
    static int last_t = -1;
    static int last_s = -1;

    /* Shift-based animation phases (no integer division!) */
    int qf = (frame >> 3) & 3;
    int ff = (frame >> 3) & 1;
    int tf = (frame >> 3) & 1;
    int sf = (frame >> 4) & 1;

    if (qf != last_q) {
        load_tile8(bg, T_QBLOCK, QBLOCK_FRAMES[qf]);
        last_q = qf;
    }
    if (ff != last_f) {
        load_tile8(bg, T_FLAG_TOP, FLAG_TOP_FRAMES[ff]);
        last_f = ff;
    }
    if (tf != last_t) {
        load_tile8(bg, T_TORCH, TORCH_FRAMES[tf]);
        last_t = tf;
    }
    if (sf != last_s) {
        load_tile8(bg, T_STAR_BG, STAR_BG_FRAMES[sf]);
        last_s = sf;
    }
}

static void load_all_graphics(void) {
    volatile u32 *bg = CHARBLOCK_U32(0);
    volatile u32 *obj = OBJ_CHARBLOCK_U32;

    /* Clear tile 0 (transparent) */
    for (int i = 0; i < 8; i++) bg[i] = 0;

    /* ---- BG PAL 0: Grass, Dirt & Stone Floor ---- */
    static const char *grass_top[8] = {
        "22F22232",
        "23232223",
        "33433234",
        "41454145",
        "57767577",
        "7877A787",
        "77877778",
        "87797877"
    };
    static const char *grass_l[8] = {
        ".1222232",
        "12322323",
        "13432343",
        "15414541",
        ".1767577",
        ".187A787",
        ".1787778",
        ".1879787"
    };
    static const char *grass_r[8] = {
        "22F2221.",
        "23223221",
        "33432341",
        "41454151",
        "7767571.",
        "877A781.",
        "7877771.",
        "7797871."
    };
    static const char *dirt[8] = {
        "77677877",
        "78777A67",
        "77797778",
        "87777877",
        "76778779",
        "77787677",
        "A7977787",
        "77787779"
    };
    static const char *dirt_deep[8] = {
        "88788988",
        "89881898",
        "88988889",
        "98891988",
        "89888989",
        "98198898",
        "88989881",
        "99899199"
    };
    static const char *dirt_l[8] = {
        ".1677877",
        ".1777A67",
        ".1797778",
        ".1777877",
        ".1778779",
        ".1787677",
        ".1977787",
        ".1787779"
    };
    static const char *dirt_r[8] = {
        "7767781.",
        "78777A1.",
        "7779771.",
        "8777781.",
        "7677871.",
        "7778761.",
        "A797771.",
        "7778771."
    };
    static const char *stone_top[8] = {
        "BBBBBBBB",
        "BCCCCBBC",
        "CCCDCCDC",
        "DDDD1DDD",
        "1CD1CCDC",
        "CDD1CDDD",
        "DDD1DDED",
        "EEE1EEEE"
    };

    /* ---- BG PAL 1: Brick, Wood & Stone Platforms ---- */
    static const char *brick[8] = {
        "12222221",
        "23333341",
        "23533441",
        "11111111",
        "22212222",
        "33413334",
        "35413454",
        "11111111"
    };
    static const char *wood[8] = {
        "16666661",
        "677F7798",
        "67778778",
        "11111111",
        "69777778",
        "67787F98",
        "77877788",
        "19999991"
    };
    static const char *stone[8] = {
        "1AAAAAA1",
        "ABBEBBAC",
        "ABBDABCC",
        "1CCCCCC1",
        "AAA1AAAA",
        "BBC1BBAC",
        "BDC1ABCC",
        "1CC1CCC1"
    };

    /* ---- BG PAL 2: Used Block & Flag Pole ---- */
    static const char *qused[8] = {
        "17777771",
        "78888889",
        "78699689",
        "78988989",
        "78988989",
        "78699689",
        "78999989",
        "19999991"
    };
    static const char *flag_pole[8] = {
        "..1AB1..",
        "..1AB1..",
        "..1AB1..",
        "..1AB1..",
        "..1AB1..",
        "..1AB1..",
        "..1AB1..",
        "..1AB1.."
    };

    /* ---- BG PAL 3: Level Props & Foliage ---- */
    static const char *bush_l[8] = {
        "........",
        "......11",
        "....1122",
        "...12223",
        "..122333",
        ".1233344",
        ".1334444",
        "11444444"
    };
    static const char *bush_m[8] = {
        "...11...",
        ".112211.",
        "12222221",
        "22232223",
        "23333233",
        "33343334",
        "34444444",
        "44444444"
    };
    static const char *bush_r[8] = {
        "........",
        "11......",
        "2211....",
        "32221...",
        "333221..",
        "4433321.",
        "4444331.",
        "44444411"
    };
    static const char *flower_1[8] = {
        "........",
        "..9.9...",
        ".9ABA9..",
        "..9.9...",
        "...52...",
        "..25.5..",
        "..555...",
        ".45554.."
    };
    static const char *flower_2[8] = {
        "........",
        "....9...",
        "..99B9..",
        "..9A9...",
        ".5..5...",
        ".25.52..",
        "..555...",
        ".45554.."
    };
    static const char *tuft[8] = {
        "........",
        "........",
        "........",
        "........",
        ".2..2...",
        "23.23.2.",
        "3423423.",
        "4444444."
    };
    static const char *fence[8] = {
        "........",
        ".161.161",
        "16711671",
        "17777771",
        "18888881",
        ".171.171",
        "17877781",
        "1881.181"
    };

    /* ---- BG PAL 4: BG2 Midground Parallax ---- */
    static const char *hill_l[8] = {
        ".......2",
        "......22",
        ".....223",
        "....2233",
        "...22333",
        "..223334",
        ".2233344",
        "22333444"
    };
    static const char *hill_r[8] = {
        "2.......",
        "22......",
        "322.....",
        "3322....",
        "33322...",
        "433322..",
        "4433322.",
        "44433322"
    };
    static const char *hill_fill[8] = {
        "33333333",
        "33323333",
        "33333433",
        "34333333",
        "33334333",
        "43343343",
        "44444444",
        "44444444"
    };
    static const char *hill_top[8] = {
        "..2222..",
        ".222222.",
        "22232222",
        "22333322",
        "33333333",
        "33343333",
        "34333343",
        "33333333"
    };
    static const char *tree_bg_top[8] = {
        "..5555..",
        ".555555.",
        "55565555",
        "55666556",
        "66666666",
        "66666666",
        ".667766.",
        "...77..."
    };
    static const char *tree_bg_trk[8] = {
        "...77...",
        "...77...",
        "...77...",
        "...77...",
        "...77...",
        "...77...",
        "..7777..",
        "..7777.."
    };
    static const char *castle_wall[8] = {
        "A.A..A.A",
        "AAAAAAAA",
        "88888888",
        "89888988",
        "99999999",
        "88988889",
        "88889888",
        "99999999"
    };
    static const char *castle_win[8] = {
        "88888888",
        "889BB988",
        "89BCCB98",
        "89BCCB98",
        "89BCCB98",
        "889AA988",
        "99999999",
        "88888888"
    };

    /* ---- BG PAL 5: BG3 Far Background Parallax ---- */
    static const char *cloud_tl[8] = {
        "........",
        "........",
        ".....555",
        "...55555",
        "..555555",
        ".5555555",
        "55555555",
        "55555666"
    };
    static const char *cloud_tr[8] = {
        "........",
        "........",
        "555.....",
        "55555...",
        "555555..",
        "5555555.",
        "55555555",
        "66655555"
    };
    static const char *cloud_l[8] = {
        "...55555",
        ".5555555",
        "55555555",
        "55556666",
        "66666666",
        ".7777777",
        "..777777",
        "........"
    };
    static const char *cloud_m[8] = {
        "55555555",
        "55555555",
        "55555555",
        "66655566",
        "66666666",
        "77777777",
        "77777777",
        "........"
    };
    static const char *cloud_r[8] = {
        "55555...",
        "5555555.",
        "55555555",
        "66665555",
        "66666666",
        "7777777.",
        "777777..",
        "........"
    };
    static const char *mtn_peak[8] = {
        "...44...",
        "..4444..",
        "..4424..",
        ".442223.",
        ".222233.",
        "22222333",
        "22223333",
        "22233333"
    };
    static const char *mtn_l[8] = {
        ".......2",
        "......22",
        ".....222",
        "....2222",
        "...22222",
        "..222222",
        ".2222223",
        "22222233"
    };
    static const char *mtn_r[8] = {
        "3.......",
        "33......",
        "333.....",
        "3333....",
        "33333...",
        "333333..",
        "3333333.",
        "33333333"
    };
    static const char *mtn_fill[8] = {
        "22233333",
        "22333333",
        "23333333",
        "33333333",
        "33333333",
        "33333333",
        "33333333",
        "33333333"
    };
    static const char *star_sm[8] = {
        "........",
        "........",
        "...C....",
        "..CBC...",
        "...C....",
        "........",
        "........",
        "........"
    };
    static const char *moon_tl[8] = {
        "........",
        "......88",
        "....8899",
        "...89999",
        "..8999A9",
        ".8999999",
        ".899999A",
        ".8999999"
    };
    static const char *moon_tr[8] = {
        "........",
        "88......",
        "988.....",
        "998.....",
        "9A......",
        "........",
        "........",
        "........"
    };
    static const char *moon_bl[8] = {
        ".8999999",
        ".899999A",
        "..899999",
        "..899999",
        "...89999",
        "....8899",
        "......88",
        "........"
    };
    static const char *moon_br[8] = {
        "........",
        "........",
        "........",
        "98......",
        "9988....",
        "99988...",
        "8888....",
        "........"
    };
    static const char *hud_bg[8] = {
        "33333333",
        "33333333",
        "33333333",
        "33333333",
        "33333333",
        "33333333",
        "33333333",
        "44444444"
    };

    load_tile8(bg, T_GRASS_TOP, grass_top);
    load_tile8(bg, T_GRASS_L, grass_l);
    load_tile8(bg, T_GRASS_R, grass_r);
    load_tile8(bg, T_DIRT, dirt);
    load_tile8(bg, T_DIRT_DEEP, dirt_deep);
    load_tile8(bg, T_DIRT_L, dirt_l);
    load_tile8(bg, T_DIRT_R, dirt_r);
    load_tile8(bg, T_BRICK, brick);
    load_tile8(bg, T_QUSED, qused);
    load_tile8(bg, T_WOOD, wood);
    load_tile8(bg, T_STONE, stone);
    load_tile8(bg, T_STONE_TOP, stone_top);
    load_tile8(bg, T_FLAG_POLE, flag_pole);
    load_tile8(bg, T_BUSH_L, bush_l);
    load_tile8(bg, T_BUSH_M, bush_m);
    load_tile8(bg, T_BUSH_R, bush_r);
    load_tile8(bg, T_FLOWER_1, flower_1);
    load_tile8(bg, T_FLOWER_2, flower_2);
    load_tile8(bg, T_TUFT, tuft);
    load_tile8(bg, T_FENCE, fence);
    load_tile8(bg, T_HILL_L, hill_l);
    load_tile8(bg, T_HILL_R, hill_r);
    load_tile8(bg, T_HILL_FILL, hill_fill);
    load_tile8(bg, T_HILL_TOP, hill_top);
    load_tile8(bg, T_TREE_BG_TOP, tree_bg_top);
    load_tile8(bg, T_TREE_BG_TRK, tree_bg_trk);
    load_tile8(bg, T_CASTLE_WALL, castle_wall);
    load_tile8(bg, T_CASTLE_WIN, castle_win);
    load_tile8(bg, T_CLOUD_L, cloud_l);
    load_tile8(bg, T_CLOUD_M, cloud_m);
    load_tile8(bg, T_CLOUD_R, cloud_r);
    load_tile8(bg, T_CLOUD_TL, cloud_tl);
    load_tile8(bg, T_CLOUD_TR, cloud_tr);
    load_tile8(bg, T_MTN_L, mtn_l);
    load_tile8(bg, T_MTN_R, mtn_r);
    load_tile8(bg, T_MTN_FILL, mtn_fill);
    load_tile8(bg, T_MTN_PEAK, mtn_peak);
    load_tile8(bg, T_STAR_SM, star_sm);
    load_tile8(bg, T_MOON_TL, moon_tl);
    load_tile8(bg, T_MOON_TR, moon_tr);
    load_tile8(bg, T_MOON_BL, moon_bl);
    load_tile8(bg, T_MOON_BR, moon_br);
    load_tile8(bg, T_HUD_BG, hud_bg);

    /* Load initial animated tile frames */
    animate_bg_tiles(0);
    load_font_tiles(bg);

    /* ---------- 16x16 OAM SPRITES ---------- */
    /* Losento: 1=outline, 2=cap/tunic hi, 3=main, 4=shade, 5=deep,
                6=skin hi, 7=skin main, 8=skin sh, 9=hair/boot hi, A=main, B=dark,
                C=gold hi, D=gold sh, E=eye white, F=rim glint */
    static const char *losento_idle_1[16] = {
        ".....111111.....",
        "....12223331....",
        "...122CCCC341...",
        "...133DDDD341...",
        "...19AAAAAB81...",
        "...1A66771E71...",
        "....18777781....",
        "...1123CC3211...",
        "..16233333441...",
        "..17134CD43181..",
        "...1144444511...",
        "....14555551....",
        "....14511541....",
        "...19AA11AA91...",
        "...1ABB..BBA1...",
        "...1111..1111..."
    };
    static const char *losento_idle_2[16] = {
        "................",
        ".....111111.....",
        "....12223331....",
        "...122CCCC341...",
        "...133DDDD341...",
        "...19AAAAAB81...",
        "...1A66771E71...",
        "....18777781....",
        "...1123CC3211...",
        "..16233333441...",
        "..17134CD43181..",
        "...1144444511...",
        "....14511541....",
        "...19AA11AA91...",
        "...1ABB..BBA1...",
        "...1111..1111..."
    };
    static const char *losento_walk_1[16] = {
        ".....111111.....",
        "....12223331....",
        "...122CCCC341...",
        "...133DDDD341...",
        "...19AAAAAB81...",
        "...1A66771E71...",
        "....18777781....",
        "...1123CC3211...",
        "..16233333441...",
        "...1134CD43161..",
        "...1444445511...",
        "...145111541....",
        "..19A1...1A91...",
        "..1AB1....1B1...",
        "..111......11...",
        "................"
    };
    static const char *losento_walk_2[16] = {
        "................",
        ".....111111.....",
        "....12223331....",
        "...122CCCC341...",
        "...133DDDD341...",
        "...19AAAAAB81...",
        "...1A66771E71...",
        "....18777781....",
        "...1123CC3211...",
        "...1233333441...",
        "...1134CD4311...",
        "....14555541....",
        "....19AA1541....",
        "....1ABB1A91....",
        "....1111.111....",
        "................"
    };
    static const char *losento_walk_3[16] = {
        ".....111111.....",
        "....12223331....",
        "...122CCCC341...",
        "...133DDDD341...",
        "...19AAAAAB81...",
        "...1A66771E71...",
        "....18777781....",
        "...1123CC3211...",
        "..14433333261...",
        "..18134CD4311...",
        "...115444441....",
        "....145111541...",
        "...19A1...1A91..",
        "...1B1....1AB1..",
        "...11......111..",
        "................"
    };
    static const char *losento_jump[16] = {
        ".....111111.11..",
        "....12223331671.",
        "...122CCCC3421..",
        "...133DDDD341...",
        "...19AAAAAB81...",
        "...1A66771E71...",
        "....18777781....",
        "..1123CC3321....",
        ".16233333441....",
        ".11134CD431.....",
        "...14455551.....",
        "...1451..191....",
        "..19A1...1AB1...",
        "..1AB1....111...",
        "..111...........",
        "................"
    };
    static const char *losento_fall[16] = {
        ".11..111111..11.",
        "1671122233311671",
        ".1222CCCC34221..",
        "..133DDDD3411...",
        "...19AAAAAB81...",
        "...1A66771E71...",
        "....18777781....",
        "...1233CC3321...",
        "...1334CD4341...",
        "...1444444541...",
        "..14451115441...",
        "..151....151....",
        "..19A1..1A91....",
        "..1BB1..1BB1....",
        "..1111..1111....",
        "................"
    };

    /* Ladybug: 1=outline, 2=spec, 3=scarlet, 4=crimson, 5=shade, 6=spot, 7=head sheen, 8=eye, 9=rim */
    static const char *ladybug_1[16] = {
        "................",
        "................",
        "................",
        "................",
        "......11111.....",
        "....113322311...",
        "...13223333441..",
        "..1336633663441.",
        ".11436644664451.",
        "1711444444445511",
        "181166555555511.",
        "11119999999911..",
        "..1.11....11.1..",
        "..1..1....1..1..",
        "................",
        "................"
    };
    static const char *ladybug_2[16] = {
        "................",
        "................",
        "................",
        "................",
        "......11111.....",
        "....113322311...",
        "...13223333441..",
        "..1336633663441.",
        ".11436644664451.",
        "1711444444445511",
        "181166555555511.",
        "11119999999911..",
        "...1.11..11.1...",
        "..1...1..1...1..",
        "................",
        "................"
    };

    /* Beetle: 1=outline, 2=cyan spec, 3=teal sheen, 4=indigo main, 5=violet shade,
               6=horn gold, 7=horn bronze, 8=eye orange, 9=belly slate */
    static const char *beetle_1[16] = {
        "................",
        "................",
        "................",
        "................",
        "..1...1111111...",
        ".1611143223441..",
        ".17614332334451.",
        "..1144433444451.",
        ".18144444444551.",
        ".11144434445551.",
        ".11155555555511.",
        "..119999999911..",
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
        "..1...1111111...",
        ".1611143223441..",
        ".17614332334451.",
        "..1144433444451.",
        ".18144444444551.",
        ".11144434445551.",
        ".11155555555511.",
        "..119999999911..",
        "...1..1..1..1...",
        "...1..1..1..1...",
        "................",
        "................"
    };

    /* Bird: 1=outline, 2=hi cream, 3=canary yellow, 4=amber shade, 5=wing white,
             6=wing grey, 7=beak hi, 8=beak sh, 9=tail hi, A=tail dark, B=eye glint */
    static const char *bird_1[16] = {
        "................",
        ".....11111......",
        "....1222331.....",
        "...12331B331....",
        "..17333333311...",
        ".1783333333391..",
        "..11355553399A1.",
        "...135555633AA1.",
        "...14366664111..",
        "....1444441.....",
        ".....11111......",
        "......7.8.......",
        "................",
        "................",
        "................",
        "................"
    };
    static const char *bird_2[16] = {
        "................",
        ".....11111..11..",
        "....12223311551.",
        "...12331B335561.",
        "..173333333661..",
        ".1783333333391..",
        "..11333333399A1.",
        "...133333333AA1.",
        "...14444444111..",
        "....1444441.....",
        ".....11111......",
        "......8.7.......",
        "................",
        "................",
        "................",
        "................"
    };

    /* Glossy 3D Apple (Green Bank 6 & Red Bank 7):
       1=outline, 2=spec, 3=bright, 4=main, 5=shade, 6=deep, 7=leaf hi, 8=leaf mid,
       9=leaf dark, A=stem hi, B=stem dark, C=bounce glint */
    static const char *apple_shape[16] = {
        "................",
        ".......1AB1771..",
        ".......1AB7891..",
        "....1111B1111...",
        "...13333444441..",
        "..1322334444451.",
        "..1323344444551.",
        "..1333444444551.",
        "..1444444445561.",
        "..1444444445561.",
        "...144444455C1..",
        "...15544455661..",
        "....166556661...",
        ".....111.111....",
        "................",
        "................"
    };

    /* Golden Star: 1=outline, 2=white-gold glint, 3=bright gold, 4=main gold, 5=amber, 6=copper, 7=pale inner */
    static const char *star_1[16] = {
        "................",
        ".......11.......",
        "......1321......",
        "......1321......",
        "..111113411111..",
        ".13277734444561.",
        "..134444444551..",
        "...1344444551...",
        "...1344444561...",
        "..134411115661..",
        "..1451....1661..",
        ".1561......1661.",
        ".111........111.",
        "................",
        "................",
        "................"
    };
    static const char *star_2[16] = {
        "................",
        ".......11..2....",
        "......1271......",
        "......1231......",
        "..111113411111..",
        ".12773334445561.",
        "..133444445551..",
        "...1344444551...",
        "...1444445561...",
        "..144511115661..",
        "..1561....1661..",
        ".1661......1661.",
        ".111........111.",
        "................",
        "................",
        "................"
    };

    /* Plasma Fireball (uses Bank 7: 1=ember, 3/4/5=red-orange, D=white-yellow, E=gold, F=orange) */
    static const char *fireball_1[16] = {
        "................",
        "................",
        ".......111......",
        ".....11FF311....",
        "....1F3EEEF31...",
        "...1F3EDDDFF1...",
        "...13EDDDDE31...",
        "...13EDDDDE31...",
        "...1F3EDDEF31...",
        "....1F3EEF311...",
        ".....113331.....",
        ".......111......",
        "................",
        "................",
        "................",
        "................"
    };
    static const char *fireball_2[16] = {
        "................",
        "................",
        "......1111......",
        "....113FF311....",
        "...13FEEEF3F1...",
        "...13EDDDDE31...",
        "..1FEDDDDDDEF1..",
        "...13EDDDDE31...",
        "...1F3EEEF3F1...",
        "....113FF311....",
        "......1111......",
        "................",
        "................",
        "................",
        "................",
        "................"
    };

    /* 16x8 Translucent Ground Drop-Shadow (Bank 9, index 1) */
    static const char *shadow_16x8[8] = {
        "................",
        "................",
        "....11111111....",
        "..111111111111..",
        ".11111111111111.",
        "..111111111111..",
        "....11111111....",
        "................"
    };

    /* 8x8 FX Particles (Bank 9) */
    static const char *part_spark[8] = {
        "...5....",
        "...4....",
        "..545...",
        "5444445.",
        "..545...",
        "...4....",
        "...5....",
        "........"
    };
    static const char *part_dust[8] = {
        "........",
        "..222...",
        ".22223..",
        ".22233..",
        "..3333..",
        "...33...",
        "........",
        "........"
    };
    static const char *part_star[8] = {
        "...5....",
        "..545...",
        "5544455.",
        ".64446..",
        "..565...",
        ".5...5..",
        "........",
        "........"
    };

    load_sprite16(obj, SP_LOSENTO_IDLE_1, losento_idle_1);
    load_sprite16(obj, SP_LOSENTO_IDLE_2, losento_idle_2);
    load_sprite16(obj, SP_LOSENTO_WALK_1, losento_walk_1);
    load_sprite16(obj, SP_LOSENTO_WALK_2, losento_walk_2);
    load_sprite16(obj, SP_LOSENTO_WALK_3, losento_walk_3);
    load_sprite16(obj, SP_LOSENTO_JUMP,   losento_jump);
    load_sprite16(obj, SP_LOSENTO_FALL,   losento_fall);
    load_sprite16(obj, SP_LADYBUG_1,      ladybug_1);
    load_sprite16(obj, SP_LADYBUG_2,      ladybug_2);
    load_sprite16(obj, SP_BEETLE_1,       beetle_1);
    load_sprite16(obj, SP_BEETLE_2,       beetle_2);
    load_sprite16(obj, SP_BIRD_1,         bird_1);
    load_sprite16(obj, SP_BIRD_2,         bird_2);
    load_sprite16(obj, SP_APPLE_GREEN,    apple_shape);
    load_sprite16(obj, SP_APPLE_RED,      apple_shape);
    load_sprite16(obj, SP_STAR_1,         star_1);
    load_sprite16(obj, SP_STAR_2,         star_2);
    load_sprite16(obj, SP_FIREBALL_1,     fireball_1);
    load_sprite16(obj, SP_FIREBALL_2,     fireball_2);
    load_sprite16x8(obj, SP_SHADOW,       shadow_16x8);
    load_tile8(obj, SP_PART_SPARK,        part_spark);
    load_tile8(obj, SP_PART_DUST,         part_dust);
    load_tile8(obj, SP_PART_STAR,         part_star);

    /* ---------- OBJECT PALETTES (15-color ramps per bank) ---------- */
    /* Bank 0: Losento Normal (Cobalt tunic, amber gold trim) */
    OBJ_PALETTE[0 * 16 + 1]  = RGB15(2, 3, 6);
    OBJ_PALETTE[0 * 16 + 2]  = RGB15(10, 20, 31);
    OBJ_PALETTE[0 * 16 + 3]  = RGB15(5, 13, 27);
    OBJ_PALETTE[0 * 16 + 4]  = RGB15(3, 8, 19);
    OBJ_PALETTE[0 * 16 + 5]  = RGB15(2, 4, 12);
    OBJ_PALETTE[0 * 16 + 6]  = RGB15(31, 26, 20);
    OBJ_PALETTE[0 * 16 + 7]  = RGB15(30, 21, 14);
    OBJ_PALETTE[0 * 16 + 8]  = RGB15(24, 15, 9);
    OBJ_PALETTE[0 * 16 + 9]  = RGB15(19, 10, 4);
    OBJ_PALETTE[0 * 16 + 10] = RGB15(13, 6, 2);
    OBJ_PALETTE[0 * 16 + 11] = RGB15(7, 3, 1);
    OBJ_PALETTE[0 * 16 + 12] = RGB15(31, 27, 9);
    OBJ_PALETTE[0 * 16 + 13] = RGB15(25, 16, 3);
    OBJ_PALETTE[0 * 16 + 14] = RGB15(31, 31, 31);
    OBJ_PALETTE[0 * 16 + 15] = RGB15(25, 29, 31);

    /* Bank 1: Losento Green Apple Power (Emerald tunic, lime trim) */
    OBJ_PALETTE[1 * 16 + 1]  = RGB15(2, 5, 2);
    OBJ_PALETTE[1 * 16 + 2]  = RGB15(10, 30, 14);
    OBJ_PALETTE[1 * 16 + 3]  = RGB15(4, 22, 9);
    OBJ_PALETTE[1 * 16 + 4]  = RGB15(2, 14, 5);
    OBJ_PALETTE[1 * 16 + 5]  = RGB15(1, 8, 3);
    OBJ_PALETTE[1 * 16 + 6]  = RGB15(31, 26, 20);
    OBJ_PALETTE[1 * 16 + 7]  = RGB15(30, 22, 15);
    OBJ_PALETTE[1 * 16 + 8]  = RGB15(24, 15, 9);
    OBJ_PALETTE[1 * 16 + 9]  = RGB15(18, 10, 4);
    OBJ_PALETTE[1 * 16 + 10] = RGB15(12, 6, 2);
    OBJ_PALETTE[1 * 16 + 11] = RGB15(7, 3, 1);
    OBJ_PALETTE[1 * 16 + 12] = RGB15(25, 31, 11);
    OBJ_PALETTE[1 * 16 + 13] = RGB15(16, 24, 4);
    OBJ_PALETTE[1 * 16 + 14] = RGB15(31, 31, 31);
    OBJ_PALETTE[1 * 16 + 15] = RGB15(24, 31, 26);

    /* Bank 2: Losento Red Apple Power (Crimson tunic, radiant gold trim) */
    OBJ_PALETTE[2 * 16 + 1]  = RGB15(6, 1, 2);
    OBJ_PALETTE[2 * 16 + 2]  = RGB15(31, 12, 9);
    OBJ_PALETTE[2 * 16 + 3]  = RGB15(28, 5, 4);
    OBJ_PALETTE[2 * 16 + 4]  = RGB15(19, 2, 2);
    OBJ_PALETTE[2 * 16 + 5]  = RGB15(11, 1, 2);
    OBJ_PALETTE[2 * 16 + 6]  = RGB15(31, 27, 21);
    OBJ_PALETTE[2 * 16 + 7]  = RGB15(30, 22, 15);
    OBJ_PALETTE[2 * 16 + 8]  = RGB15(24, 15, 10);
    OBJ_PALETTE[2 * 16 + 9]  = RGB15(18, 9, 4);
    OBJ_PALETTE[2 * 16 + 10] = RGB15(12, 5, 2);
    OBJ_PALETTE[2 * 16 + 11] = RGB15(7, 2, 1);
    OBJ_PALETTE[2 * 16 + 12] = RGB15(31, 29, 10);
    OBJ_PALETTE[2 * 16 + 13] = RGB15(27, 17, 2);
    OBJ_PALETTE[2 * 16 + 14] = RGB15(31, 31, 31);
    OBJ_PALETTE[2 * 16 + 15] = RGB15(31, 28, 22);

    /* Bank 3: Ladybug */
    OBJ_PALETTE[3 * 16 + 1] = RGB15(4, 1, 2);
    OBJ_PALETTE[3 * 16 + 2] = RGB15(31, 26, 26);
    OBJ_PALETTE[3 * 16 + 3] = RGB15(31, 8, 6);
    OBJ_PALETTE[3 * 16 + 4] = RGB15(25, 3, 3);
    OBJ_PALETTE[3 * 16 + 5] = RGB15(15, 1, 2);
    OBJ_PALETTE[3 * 16 + 6] = RGB15(3, 2, 3);
    OBJ_PALETTE[3 * 16 + 7] = RGB15(12, 11, 13);
    OBJ_PALETTE[3 * 16 + 8] = RGB15(31, 30, 27);
    OBJ_PALETTE[3 * 16 + 9] = RGB15(26, 13, 4);

    /* Bank 4: Beetle */
    OBJ_PALETTE[4 * 16 + 1] = RGB15(2, 2, 5);
    OBJ_PALETTE[4 * 16 + 2] = RGB15(22, 31, 31);
    OBJ_PALETTE[4 * 16 + 3] = RGB15(7, 23, 29);
    OBJ_PALETTE[4 * 16 + 4] = RGB15(9, 8, 25);
    OBJ_PALETTE[4 * 16 + 5] = RGB15(5, 3, 15);
    OBJ_PALETTE[4 * 16 + 6] = RGB15(31, 23, 7);
    OBJ_PALETTE[4 * 16 + 7] = RGB15(20, 12, 3);
    OBJ_PALETTE[4 * 16 + 8] = RGB15(31, 13, 3);
    OBJ_PALETTE[4 * 16 + 9] = RGB15(10, 11, 16);

    /* Bank 5: Bird */
    OBJ_PALETTE[5 * 16 + 1]  = RGB15(5, 3, 2);
    OBJ_PALETTE[5 * 16 + 2]  = RGB15(31, 30, 16);
    OBJ_PALETTE[5 * 16 + 3]  = RGB15(31, 25, 5);
    OBJ_PALETTE[5 * 16 + 4]  = RGB15(26, 16, 2);
    OBJ_PALETTE[5 * 16 + 5]  = RGB15(31, 31, 30);
    OBJ_PALETTE[5 * 16 + 6]  = RGB15(20, 23, 27);
    OBJ_PALETTE[5 * 16 + 7]  = RGB15(31, 15, 3);
    OBJ_PALETTE[5 * 16 + 8]  = RGB15(22, 8, 1);
    OBJ_PALETTE[5 * 16 + 9]  = RGB15(8, 25, 29);
    OBJ_PALETTE[5 * 16 + 10] = RGB15(4, 15, 19);
    OBJ_PALETTE[5 * 16 + 11] = RGB15(31, 31, 31);

    /* Bank 6: Green Apple */
    OBJ_PALETTE[6 * 16 + 1]  = RGB15(2, 5, 2);
    OBJ_PALETTE[6 * 16 + 2]  = RGB15(27, 31, 23);
    OBJ_PALETTE[6 * 16 + 3]  = RGB15(12, 30, 9);
    OBJ_PALETTE[6 * 16 + 4]  = RGB15(6, 24, 5);
    OBJ_PALETTE[6 * 16 + 5]  = RGB15(3, 16, 3);
    OBJ_PALETTE[6 * 16 + 6]  = RGB15(2, 10, 2);
    OBJ_PALETTE[6 * 16 + 7]  = RGB15(14, 30, 8);
    OBJ_PALETTE[6 * 16 + 8]  = RGB15(6, 21, 5);
    OBJ_PALETTE[6 * 16 + 9]  = RGB15(3, 13, 3);
    OBJ_PALETTE[6 * 16 + 10] = RGB15(20, 12, 5);
    OBJ_PALETTE[6 * 16 + 11] = RGB15(12, 6, 2);
    OBJ_PALETTE[6 * 16 + 12] = RGB15(16, 28, 11);

    /* Bank 7: Red Apple & Plasma Fireball */
    OBJ_PALETTE[7 * 16 + 1]  = RGB15(6, 1, 1);
    OBJ_PALETTE[7 * 16 + 2]  = RGB15(31, 27, 25);
    OBJ_PALETTE[7 * 16 + 3]  = RGB15(31, 9, 6);
    OBJ_PALETTE[7 * 16 + 4]  = RGB15(26, 3, 3);
    OBJ_PALETTE[7 * 16 + 5]  = RGB15(18, 1, 2);
    OBJ_PALETTE[7 * 16 + 6]  = RGB15(11, 1, 2);
    OBJ_PALETTE[7 * 16 + 7]  = RGB15(12, 29, 9);
    OBJ_PALETTE[7 * 16 + 8]  = RGB15(5, 20, 5);
    OBJ_PALETTE[7 * 16 + 9]  = RGB15(3, 12, 3);
    OBJ_PALETTE[7 * 16 + 10] = RGB15(20, 12, 5);
    OBJ_PALETTE[7 * 16 + 11] = RGB15(12, 6, 2);
    OBJ_PALETTE[7 * 16 + 12] = RGB15(30, 14, 7);
    OBJ_PALETTE[7 * 16 + 13] = RGB15(31, 31, 25);
    OBJ_PALETTE[7 * 16 + 14] = RGB15(31, 26, 6);
    OBJ_PALETTE[7 * 16 + 15] = RGB15(31, 14, 2);

    /* Bank 8: Golden Star */
    OBJ_PALETTE[8 * 16 + 1] = RGB15(10, 5, 1);
    OBJ_PALETTE[8 * 16 + 2] = RGB15(31, 31, 26);
    OBJ_PALETTE[8 * 16 + 3] = RGB15(31, 29, 10);
    OBJ_PALETTE[8 * 16 + 4] = RGB15(31, 23, 3);
    OBJ_PALETTE[8 * 16 + 5] = RGB15(25, 15, 1);
    OBJ_PALETTE[8 * 16 + 6] = RGB15(18, 9, 1);
    OBJ_PALETTE[8 * 16 + 7] = RGB15(31, 30, 18);

    /* Bank 9: FX Particles & Shadow */
    OBJ_PALETTE[9 * 16 + 1] = RGB15(1, 1, 2);
    OBJ_PALETTE[9 * 16 + 2] = RGB15(29, 28, 25);
    OBJ_PALETTE[9 * 16 + 3] = RGB15(20, 19, 17);
    OBJ_PALETTE[9 * 16 + 4] = RGB15(31, 31, 30);
    OBJ_PALETTE[9 * 16 + 5] = RGB15(31, 25, 7);
    OBJ_PALETTE[9 * 16 + 6] = RGB15(31, 14, 3);
    OBJ_PALETTE[9 * 16 + 7] = RGB15(22, 30, 31);
}

#endif
