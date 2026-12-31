#ifndef STELLAR_KICK_ASSETS_H
#define STELLAR_KICK_ASSETS_H

#include "gba_regs.h"

/* Screenblocks & Charblocks (strictly disjoint) */
#define CBB_HUD_GOAL   0
#define CBB_STADIUM    1
#define CBB_PITCH      2

#define SBB_BG0_HUD    28
#define SBB_BG1_GOAL   29
#define SBB_BG2_PITCH  30
#define SBB_BG3_STAD   31

/* BG1 goal canvas origin in tiles/pixels */
#define GOAL_TILE_X    6
#define GOAL_TILE_Y    4
#define GOAL_TILES_W   18   /* 144 px wide */
#define GOAL_TILES_H   7    /* 56 px tall  */
#define GOAL_BASE_TILE 128

/* Visible goal opening in screen pixels */
#define GOAL_LEFT_X    55
#define GOAL_RIGHT_X   184
#define GOAL_TOP_Y     39
#define GOAL_LINE_Y    84

/* Penalty spot in screen pixels */
#define SPOT_X         120
#define SPOT_Y         134

/* OBJ tile indices (1D mapping) */
#define OBJ_TILE_BALL      0    /* 16x16 = 4 tiles */
#define OBJ_TILE_SHADOW    4    /* 16x8  = 2 tiles */
#define OBJ_TILE_RETICLE   8    /* 16x16 = 4 tiles */
#define OBJ_TILE_PARTICLE  12   /* 8x8 confetti */
#define OBJ_TILE_SPARK     13   /* 8x8 star spark */
#define OBJ_TILE_PUFF      14   /* 8x8 turf puff */
#define OBJ_TILE_ARROW     15   /* 8x8 chevron */
#define OBJ_TILE_GK_BASE   16   /* 6 frames x 16 tiles = 96 tiles (16..111) */
#define OBJ_TILE_STR_BASE  112  /* 3 frames x 16 tiles = 48 tiles (112..159) */

/* Font tile mapping in CBB 0 (0..66) */
#define TILE_EMPTY         0
#define TILE_A             1
#define TILE_0             27
#define TILE_BANG          37
#define TILE_QMARK         38
#define TILE_COLON         39
#define TILE_DASH          40
#define TILE_SLASH         41
#define TILE_DOT           42
#define TILE_PLUS          43
#define TILE_PCT           44
#define TILE_GT            45
#define TILE_LT            46
#define TILE_CIRCLE_FULL   47
#define TILE_CIRCLE_EMPTY  48
#define TILE_CROSS         49
#define TILE_SOLID         50
#define TILE_BAR_EMPTY     51
#define TILE_BAR_FILL_BASE 52 /* 52..60: 0..8 px fill */
#define TILE_BAR_SWEET     61
#define TILE_HUD_BG        62
#define TILE_HUD_BORDER_T  63
#define TILE_HUD_BORDER_B  64
#define TILE_HUD_BORDER_L  65
#define TILE_HUD_BORDER_R  66

/* 256-entry fixed-point sine table (amplitude 256) */
static const s16 SIN_LUT[256] = {
       0,    6,   13,   19,   25,   31,   38,   44,   50,   56,   62,   68,   74,   80,   86,   92,
      98,  104,  109,  115,  121,  126,  132,  137,  142,  147,  152,  157,  162,  167,  172,  177,
     181,  185,  190,  194,  198,  202,  206,  209,  213,  216,  220,  223,  226,  229,  231,  234,
     237,  239,  241,  243,  245,  247,  248,  250,  251,  252,  253,  254,  255,  255,  256,  256,
     256,  256,  256,  255,  255,  254,  253,  252,  251,  250,  248,  247,  245,  243,  241,  239,
     237,  234,  231,  229,  226,  223,  220,  216,  213,  209,  206,  202,  198,  194,  190,  185,
     181,  177,  172,  167,  162,  157,  152,  147,  142,  137,  132,  126,  121,  115,  109,  104,
      98,   92,   86,   80,   74,   68,   62,   56,   50,   44,   38,   31,   25,   19,   13,    6,
       0,   -6,  -13,  -19,  -25,  -31,  -38,  -44,  -50,  -56,  -62,  -68,  -74,  -80,  -86,  -92,
     -98, -104, -109, -115, -121, -126, -132, -137, -142, -147, -152, -157, -162, -167, -172, -177,
    -181, -185, -190, -194, -198, -202, -206, -209, -213, -216, -220, -223, -226, -229, -231, -234,
    -237, -239, -241, -243, -245, -247, -248, -250, -251, -252, -253, -254, -255, -255, -256, -256,
    -256, -256, -256, -255, -255, -254, -253, -252, -251, -250, -248, -247, -245, -243, -241, -239,
    -237, -234, -231, -229, -226, -223, -220, -216, -213, -209, -206, -202, -198, -194, -190, -185,
    -181, -177, -172, -167, -162, -157, -152, -147, -142, -137, -132, -126, -121, -115, -109, -104,
     -98,  -92,  -86,  -80,  -74,  -68,  -62,  -56,  -50,  -44,  -38,  -31,  -25,  -19,  -13,   -6
};

static inline s16 gba_sin(u8 a) { return SIN_LUT[a]; }
static inline s16 gba_cos(u8 a) { return SIN_LUT[(u8)(a + 64)]; }

/* Set one 4bpp pixel inside a tile buffer (each tile is 8 u32 words) */
static inline void tile_put_px(volatile u32 *base, int tile_idx, int x, int y, u8 color) {
    if (x < 0 || x >= 8 || y < 0 || y >= 8) return;
    volatile u32 *row = &base[tile_idx * 8 + y];
    int shift = x * 4;
    *row = (*row & ~(0xFU << shift)) | (((u32)(color & 0xF)) << shift);
}

static inline void tile_clear(volatile u32 *base, int tile_idx) {
    volatile u32 *t = &base[tile_idx * 8];
    for (int i = 0; i < 8; i++) t[i] = 0;
}

static inline void canvas_put_px(volatile u32 *cbb, int base_tile, int tiles_w, int x, int y, int max_w, int max_h, u8 color) {
    if (x < 0 || x >= max_w || y < 0 || y >= max_h) return;
    int tx = x >> 3;
    int ty = y >> 3;
    int lx = x & 7;
    int ly = y & 7;
    tile_put_px(cbb, base_tile + ty * tiles_w + tx, lx, ly, color);
}

static inline void canvas_fill_rect(volatile u32 *cbb, int base_tile, int tiles_w, int x, int y, int w, int h, int max_w, int max_h, u8 color) {
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            canvas_put_px(cbb, base_tile, tiles_w, px, py, max_w, max_h, color);
        }
    }
}

static inline void canvas_line(volatile u32 *cbb, int base_tile, int tiles_w, int x0, int y0, int x1, int y1, int max_w, int max_h, u8 color) {
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    for (;;) {
        canvas_put_px(cbb, base_tile, tiles_w, x0, y0, max_w, max_h, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

/* Sprite sheet helper: tiles arranged sequentially left-to-right, top-to-bottom (1D mapping) */
static inline void spr_put_px(int base_tile, int tiles_w, int x, int y, int w, int h, u8 color) {
    if (x < 0 || x >= w || y < 0 || y >= h) return;
    int tx = x >> 3;
    int ty = y >> 3;
    tile_put_px(OBJ_CHARBLOCK_U32, base_tile + ty * tiles_w + tx, x & 7, y & 7, color);
}

static inline void spr_fill_rect(int base_tile, int tiles_w, int x, int y, int rw, int rh, int w, int h, u8 color) {
    for (int py = y; py < y + rh; py++) {
        for (int px = x; px < x + rw; px++) {
            spr_put_px(base_tile, tiles_w, px, py, w, h, color);
        }
    }
}

static inline void spr_clear(int base_tile, int num_tiles) {
    for (int i = 0; i < num_tiles; i++) {
        tile_clear(OBJ_CHARBLOCK_U32, base_tile + i);
    }
}

/* Compact 5x7 arcade bitmap font (packed rows, bit4=left .. bit0=right) */
static const u8 FONT_5X7[47][7] = {
    {0}, /* 0 unused */
    /* A..Z (1..26) */
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, /* A */
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, /* B */
    {0x0F,0x10,0x10,0x10,0x10,0x10,0x0F}, /* C */
    {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E}, /* D */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, /* E */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, /* F */
    {0x0F,0x10,0x10,0x13,0x11,0x11,0x0F}, /* G */
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, /* H */
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, /* I */
    {0x07,0x02,0x02,0x02,0x12,0x12,0x0C}, /* J */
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
    /* 0..9 (27..36) */
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* 0 */
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* 1 */
    {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, /* 2 */
    {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}, /* 3 */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* 4 */
    {0x1F,0x10,0x10,0x1E,0x01,0x01,0x1E}, /* 5 */
    {0x0E,0x10,0x10,0x1E,0x11,0x11,0x0E}, /* 6 */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* 8 */
    {0x0E,0x11,0x11,0x0F,0x01,0x01,0x0E}, /* 9 */
    /* Symbols (37..46) */
    {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, /* ! */
    {0x0E,0x11,0x01,0x02,0x04,0x00,0x04}, /* ? */
    {0x00,0x04,0x04,0x00,0x04,0x04,0x00}, /* : */
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, /* - */
    {0x01,0x02,0x02,0x04,0x08,0x08,0x10}, /* / */
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}, /* . */
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, /* + */
    {0x19,0x1A,0x02,0x04,0x08,0x0B,0x13}, /* % */
    {0x10,0x08,0x04,0x02,0x04,0x08,0x10}, /* > */
    {0x02,0x04,0x08,0x10,0x08,0x04,0x02}, /* < */
};

static inline int char_to_tile(char c) {
    if (c >= 'A' && c <= 'Z') return TILE_A + (c - 'A');
    if (c >= 'a' && c <= 'z') return TILE_A + (c - 'a');
    if (c >= '0' && c <= '9') return TILE_0 + (c - '0');
    switch (c) {
        case '!': return TILE_BANG;
        case '?': return TILE_QMARK;
        case ':': return TILE_COLON;
        case '-': return TILE_DASH;
        case '/': return TILE_SLASH;
        case '.': return TILE_DOT;
        case '+': return TILE_PLUS;
        case '%': return TILE_PCT;
        case '>': return TILE_GT;
        case '<': return TILE_LT;
        default:  return TILE_EMPTY;
    }
}

/* Tiny 3x5 ad-board pixel stamps */
static void draw_tiny_char(volatile u32 *cbb, int base_tile, int tw, int x, int y, int mw, int mh, char c, u8 col) {
    static const u8 rows[26][5] = {
        {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},{7,4,6,4,7},
        {7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,2},
        {5,6,4,6,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},{2,5,5,5,2},
        {6,5,6,4,4},{2,5,5,6,3},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},
        {5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},
        {7,1,2,4,7}
    };
    if (c < 'A' || c > 'Z') return;
    const u8 *g = rows[c - 'A'];
    for (int r = 0; r < 5; r++) {
        for (int b = 0; b < 3; b++) {
            if (g[r] & (1 << (2 - b))) {
                canvas_put_px(cbb, base_tile, tw, x + b, y + r, mw, mh, col);
            }
        }
    }
}

static void draw_tiny_str(volatile u32 *cbb, int base_tile, int tw, int x, int y, int mw, int mh, const char *s, u8 col) {
    int cx = x;
    while (*s) {
        if (*s != ' ') draw_tiny_char(cbb, base_tile, tw, cx, y, mw, mh, *s, col);
        cx += 4;
        s++;
    }
}

static void init_palettes(void) {
    /* BG Palbank 0: HUD crisp white/navy/gold/crimson/emerald/cyan */
    BG_PALETTE[0]  = RGB15(2, 4, 10);    /* overwritten per-line by HDMA */
    BG_PALETTE[1]  = RGB15(31, 31, 31);  /* pure white text */
    BG_PALETTE[2]  = RGB15(1, 2, 6);     /* crisp drop shadow / outline */
    BG_PALETTE[3]  = RGB15(3, 6, 12);    /* HUD dark navy pill bg */
    BG_PALETTE[4]  = RGB15(10, 15, 24);  /* HUD bevel border */
    BG_PALETTE[5]  = RGB15(31, 25, 6);   /* gold */
    BG_PALETTE[6]  = RGB15(30, 8, 8);    /* crimson */
    BG_PALETTE[7]  = RGB15(6, 28, 12);   /* emerald */
    BG_PALETTE[8]  = RGB15(12, 26, 31);  /* cyan */
    BG_PALETTE[9]  = RGB15(18, 20, 24);  /* muted grey */
    BG_PALETTE[10] = RGB15(31, 16, 3);   /* amber */
    BG_PALETTE[11] = RGB15(22, 24, 28);  /* silver */
    BG_PALETTE[12] = RGB15(5, 11, 22);   /* meter trough */
    BG_PALETTE[13] = RGB15(31, 28, 18);  /* warm highlight */
    BG_PALETTE[14] = RGB15(2, 4, 8);     /* dark slate */
    BG_PALETTE[15] = RGB15(26, 30, 31);  /* ice white */

    /* BG Palbank 1: Night Stadium (stars, floodlights, steel, stands, crowd, ad-boards) */
    BG_PALETTE[16 + 0]  = 0;
    BG_PALETTE[16 + 1]  = RGB15(2, 3, 7);     /* dark roof / steel shadow */
    BG_PALETTE[16 + 2]  = RGB15(5, 7, 13);    /* roof truss */
    BG_PALETTE[16 + 3]  = RGB15(9, 12, 19);   /* steel highlight */
    BG_PALETTE[16 + 4]  = RGB15(4, 5, 10);    /* stand riser dark */
    BG_PALETTE[16 + 5]  = RGB15(7, 9, 14);    /* stand riser mid */
    BG_PALETTE[16 + 6]  = RGB15(31, 31, 28);  /* floodlight core white */
    BG_PALETTE[16 + 7]  = RGB15(28, 28, 18);  /* floodlight warm halo */
    BG_PALETTE[16 + 8]  = RGB15(10, 15, 25);  /* faint light cone */
    BG_PALETTE[16 + 9]  = RGB15(14, 18, 26);  /* ad-board frame */
    BG_PALETTE[16 + 10] = RGB15(29, 7, 6);    /* crowd red / ad red */
    BG_PALETTE[16 + 11] = RGB15(6, 17, 30);   /* crowd blue / ad blue */
    BG_PALETTE[16 + 12] = RGB15(30, 23, 5);   /* crowd gold / ad gold */
    BG_PALETTE[16 + 13] = RGB15(19, 25, 31);  /* crowd white/cyan */
    BG_PALETTE[16 + 14] = RGB15(8, 26, 15);   /* ad emerald */
    BG_PALETTE[16 + 15] = RGB15(27, 14, 10);  /* crowd skin/warm */

    /* BG Palbank 2: Perspective Emerald Pitch */
    BG_PALETTE[32 + 0]  = 0;
    BG_PALETTE[32 + 1]  = RGB15(2, 11, 4);    /* darkest horizon turf */
    BG_PALETTE[32 + 2]  = RGB15(3, 15, 5);    /* deep mowed band */
    BG_PALETTE[32 + 3]  = RGB15(4, 18, 6);    /* mid-dark mowed band */
    BG_PALETTE[32 + 4]  = RGB15(5, 21, 7);    /* mid mowed band */
    BG_PALETTE[32 + 5]  = RGB15(6, 23, 8);    /* bright mowed band */
    BG_PALETTE[32 + 6]  = RGB15(8, 25, 10);   /* sunlit highlight speck */
    BG_PALETTE[32 + 7]  = RGB15(29, 31, 29);  /* crisp white chalk line */
    BG_PALETTE[32 + 8]  = RGB15(18, 26, 20);  /* soft chalk anti-alias */
    BG_PALETTE[32 + 9]  = RGB15(1, 8, 3);     /* deep shadow edge */

    /* BG Palbank 3: 3D Goal Frame & Net */
    BG_PALETTE[48 + 0]  = 0;
    BG_PALETTE[48 + 1]  = RGB15(31, 31, 31);  /* front post highlight */
    BG_PALETTE[48 + 2]  = RGB15(24, 25, 27);  /* front post mid */
    BG_PALETTE[48 + 3]  = RGB15(14, 16, 20);  /* post shade */
    BG_PALETTE[48 + 4]  = RGB15(6, 8, 12);    /* post edge outline */
    BG_PALETTE[48 + 5]  = RGB15(21, 24, 27);  /* side/roof net cord */
    BG_PALETTE[48 + 6]  = RGB15(14, 17, 21);  /* back net cord */
    BG_PALETTE[48 + 7]  = RGB15(18, 20, 23);  /* back stanchion bar */

    /* BG Palbank 4: Gold Title / Celebration Text */
    BG_PALETTE[64 + 0]  = 0;
    BG_PALETTE[64 + 1]  = RGB15(31, 26, 6);   /* bright gold */
    BG_PALETTE[64 + 2]  = RGB15(4, 2, 1);     /* dark outline */
    BG_PALETTE[64 + 3]  = RGB15(3, 6, 12);
    BG_PALETTE[64 + 4]  = RGB15(31, 18, 3);   /* deep amber */
    BG_PALETTE[64 + 5]  = RGB15(31, 31, 22);  /* gleam */

    /* BG Palbank 5: Outcome & Power Bar Accents (Green / Amber / Red) */
    BG_PALETTE[80 + 0]  = 0;
    BG_PALETTE[80 + 1]  = RGB15(6, 29, 11);   /* sweet spot green */
    BG_PALETTE[80 + 2]  = RGB15(2, 4, 8);     /* shadow */
    BG_PALETTE[80 + 3]  = RGB15(3, 6, 12);    /* trough */
    BG_PALETTE[80 + 4]  = RGB15(31, 25, 5);   /* amber mid */
    BG_PALETTE[80 + 5]  = RGB15(31, 7, 7);    /* danger crimson */
    BG_PALETTE[80 + 6]  = RGB15(31, 31, 31);  /* marker white */
    BG_PALETTE[80 + 7]  = RGB15(12, 27, 31);  /* cyan info */

    /* OBJ Palbank 0: Soccer Ball */
    OBJ_PALETTE[0]  = 0;
    OBJ_PALETTE[1]  = RGB15(31, 31, 31); /* bright white */
    OBJ_PALETTE[2]  = RGB15(24, 25, 27); /* soft grey */
    OBJ_PALETTE[3]  = RGB15(16, 17, 20); /* rim shadow */
    OBJ_PALETTE[4]  = RGB15(3, 4, 6);    /* charcoal pentagon */
    OBJ_PALETTE[5]  = RGB15(10, 11, 14); /* dark seam */
    OBJ_PALETTE[6]  = RGB15(31, 30, 22); /* specular gleam */

    /* OBJ Palbank 1: Goalkeeper (Neon Lime/Yellow + Teal gloves) */
    OBJ_PALETTE[16 + 0] = 0;
    OBJ_PALETTE[16 + 1] = RGB15(2, 3, 5);    /* outline */
    OBJ_PALETTE[16 + 2] = RGB15(24, 31, 5);  /* neon lime jersey */
    OBJ_PALETTE[16 + 3] = RGB15(14, 21, 3);  /* jersey shade */
    OBJ_PALETTE[16 + 4] = RGB15(4, 5, 7);    /* black shorts */
    OBJ_PALETTE[16 + 5] = RGB15(28, 20, 14); /* skin */
    OBJ_PALETTE[16 + 6] = RGB15(8, 5, 3);    /* hair */
    OBJ_PALETTE[16 + 7] = RGB15(10, 29, 28); /* teal gloves */
    OBJ_PALETTE[16 + 8] = RGB15(31, 31, 31); /* white cuffs/socks */
    OBJ_PALETTE[16 + 9] = RGB15(31, 11, 3);  /* orange boots */

    /* OBJ Palbank 2: Player Striker (Crimson & White) */
    OBJ_PALETTE[32 + 0] = 0;
    OBJ_PALETTE[32 + 1] = RGB15(3, 2, 3);    /* outline */
    OBJ_PALETTE[32 + 2] = RGB15(29, 5, 6);   /* crimson jersey */
    OBJ_PALETTE[32 + 3] = RGB15(18, 2, 3);   /* jersey shade */
    OBJ_PALETTE[32 + 4] = RGB15(30, 30, 31); /* white shorts */
    OBJ_PALETTE[32 + 5] = RGB15(27, 19, 13); /* skin */
    OBJ_PALETTE[32 + 6] = RGB15(5, 3, 2);    /* dark hair */
    OBJ_PALETTE[32 + 7] = RGB15(29, 5, 6);   /* red socks */
    OBJ_PALETTE[32 + 8] = RGB15(31, 25, 6);  /* gold trim/boots */
    OBJ_PALETTE[32 + 9] = RGB15(21, 22, 25); /* shorts shade */

    /* OBJ Palbank 3: CPU Striker (Royal Blue & Gold) */
    OBJ_PALETTE[48 + 0] = 0;
    OBJ_PALETTE[48 + 1] = RGB15(2, 3, 6);    /* outline */
    OBJ_PALETTE[48 + 2] = RGB15(4, 14, 30);  /* royal blue jersey */
    OBJ_PALETTE[48 + 3] = RGB15(2, 8, 19);   /* jersey shade */
    OBJ_PALETTE[48 + 4] = RGB15(3, 5, 11);   /* navy shorts */
    OBJ_PALETTE[48 + 5] = RGB15(26, 18, 12); /* skin */
    OBJ_PALETTE[48 + 6] = RGB15(12, 8, 3);   /* brown hair */
    OBJ_PALETTE[48 + 7] = RGB15(30, 24, 5);  /* gold socks/trim */
    OBJ_PALETTE[48 + 8] = RGB15(31, 31, 31); /* white trim/boots */
    OBJ_PALETTE[48 + 9] = RGB15(8, 18, 31);  /* blue highlight */

    /* OBJ Palbank 4: Reticle, Shadow, Sparks, Arrows */
    OBJ_PALETTE[64 + 0] = 0;
    OBJ_PALETTE[64 + 1] = RGB15(31, 31, 31); /* white */
    OBJ_PALETTE[64 + 2] = RGB15(31, 25, 5);  /* gold */
    OBJ_PALETTE[64 + 3] = RGB15(31, 7, 7);   /* red */
    OBJ_PALETTE[64 + 4] = RGB15(10, 28, 31); /* cyan */
    OBJ_PALETTE[64 + 5] = RGB15(1, 3, 2);    /* dark ground shadow */
    OBJ_PALETTE[64 + 6] = RGB15(1, 2, 4);    /* outline */
    OBJ_PALETTE[64 + 7] = RGB15(6, 29, 12);  /* emerald */

    /* OBJ Palbank 5: Confetti & FX */
    OBJ_PALETTE[80 + 0] = 0;
    OBJ_PALETTE[80 + 1] = RGB15(31, 25, 5);  /* gold */
    OBJ_PALETTE[80 + 2] = RGB15(31, 8, 8);   /* crimson */
    OBJ_PALETTE[80 + 3] = RGB15(8, 28, 31);  /* cyan */
    OBJ_PALETTE[80 + 4] = RGB15(8, 30, 12);  /* emerald */
    OBJ_PALETTE[80 + 5] = RGB15(31, 31, 31); /* white */
    OBJ_PALETTE[80 + 6] = RGB15(10, 22, 8);  /* turf puff green */
}

static void generate_hud_tiles(void) {
    volatile u32 *cbb = CHARBLOCK_U32(CBB_HUD_GOAL);
    for (int i = 0; i < 70; i++) tile_clear(cbb, i);

    /* Font glyphs with 1px dark shadow for sharp readability over stadium/grass */
    for (int idx = 1; idx < 47; idx++) {
        for (int r = 0; r < 7; r++) {
            u8 bits = FONT_5X7[idx][r];
            for (int c = 0; c < 5; c++) {
                if (bits & (1 << (4 - c))) {
                    tile_put_px(cbb, idx, c + 2, r + 1, 2); /* drop shadow */
                }
            }
        }
        for (int r = 0; r < 7; r++) {
            u8 bits = FONT_5X7[idx][r];
            for (int c = 0; c < 5; c++) {
                if (bits & (1 << (4 - c))) {
                    tile_put_px(cbb, idx, c + 1, r, 1); /* foreground */
                }
            }
        }
    }

    /* Filled goal dot (tile 47) */
    for (int y = 1; y <= 6; y++) {
        for (int x = 1; x <= 6; x++) {
            int dx = x * 2 - 7;
            int dy = y * 2 - 7;
            if (dx * dx + dy * dy <= 25) {
                tile_put_px(cbb, TILE_CIRCLE_FULL, x, y, dx * dx + dy * dy <= 12 ? 7 : 2);
            }
        }
    }
    /* Empty round dot (tile 48) */
    for (int y = 1; y <= 6; y++) {
        for (int x = 1; x <= 6; x++) {
            int dx = x * 2 - 7;
            int dy = y * 2 - 7;
            int d2 = dx * dx + dy * dy;
            if (d2 >= 10 && d2 <= 25) {
                tile_put_px(cbb, TILE_CIRCLE_EMPTY, x, y, 9);
            }
        }
    }
    /* Miss cross X (tile 49) */
    for (int i = 1; i <= 6; i++) {
        tile_put_px(cbb, TILE_CROSS, i, i, 6);
        tile_put_px(cbb, TILE_CROSS, i, 7 - i, 6);
        if (i < 6) {
            tile_put_px(cbb, TILE_CROSS, i + 1, i, 2);
        }
    }
    /* Solid fill (tile 50) */
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
            tile_put_px(cbb, TILE_SOLID, x, y, 3);

    /* Power meter empty trough (tile 51) */
    for (int x = 0; x < 8; x++) {
        tile_put_px(cbb, TILE_BAR_EMPTY, x, 1, 1);
        tile_put_px(cbb, TILE_BAR_EMPTY, x, 6, 1);
        for (int y = 2; y <= 5; y++) tile_put_px(cbb, TILE_BAR_EMPTY, x, y, 3);
    }
    /* Power meter partial fill tiles (52..60 = 0..8 px) */
    for (int f = 0; f <= 8; f++) {
        int ti = TILE_BAR_FILL_BASE + f;
        for (int x = 0; x < 8; x++) {
            tile_put_px(cbb, ti, x, 1, 6);
            tile_put_px(cbb, ti, x, 6, 6);
            for (int y = 2; y <= 5; y++) {
                tile_put_px(cbb, ti, x, y, x < f ? 1 : 3);
            }
        }
    }
    /* Sweet-spot marker frame (tile 61) */
    for (int x = 0; x < 8; x++) {
        tile_put_px(cbb, TILE_BAR_SWEET, x, 0, 5);
        tile_put_px(cbb, TILE_BAR_SWEET, x, 7, 5);
    }
    /* HUD navy panel fill & crisp borders */
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
            tile_put_px(cbb, TILE_HUD_BG, x, y, 3);

    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
            tile_put_px(cbb, TILE_HUD_BORDER_T, x, y, y == 0 ? 4 : 3);
            tile_put_px(cbb, TILE_HUD_BORDER_B, x, y, y == 7 ? 4 : 3);
            tile_put_px(cbb, TILE_HUD_BORDER_L, x, y, x == 0 ? 4 : 3);
            tile_put_px(cbb, TILE_HUD_BORDER_R, x, y, x == 7 ? 4 : 3);
        }
}

static void generate_goal_layer(void) {
    volatile u32 *cbb = CHARBLOCK_U32(CBB_HUD_GOAL);
    const int gw = GOAL_TILES_W * 8; /* 144 */
    const int gh = GOAL_TILES_H * 8; /* 56  */
    const int num_tiles = GOAL_TILES_W * GOAL_TILES_H;

    for (int i = 0; i < num_tiles; i++) tile_clear(cbb, GOAL_BASE_TILE + i);

    /* Back net diamond mesh (x: 11..132, y: 11..46) */
    for (int y = 11; y <= 46; y++) {
        for (int x = 11; x <= 132; x++) {
            if (((x + y) % 6 == 0) || (((x - y) + 256) % 6 == 0)) {
                canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, x, y, gw, gh, 6);
            }
        }
    }

    /* Roof net mesh (tapered trapezoid y: 6..11) */
    for (int y = 6; y <= 11; y++) {
        int lx = 6 + (y - 6);
        int rx = 137 - (y - 6);
        for (int x = lx; x <= rx; x++) {
            if (((x - lx) % 5 == 0) || (y == 8) || (y == 10)) {
                canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, x, y, gw, gh, 5);
            }
        }
    }

    /* Side left & right perspective net meshes */
    for (int x = 6; x <= 11; x++) {
        int top_y = 6 + (x - 6);
        int bot_y = 52 - (x - 6);
        for (int y = top_y; y <= bot_y; y++) {
            if (((y + x) % 4 == 0) || ((y - x + 64) % 5 == 0)) {
                canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, x, y, gw, gh, 5);
                canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 143 - x, y, gw, gh, 5);
            }
        }
    }

    /* Back inner frame bars */
    canvas_line(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 11, 11, 132, 11, gw, gh, 7);
    canvas_line(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 11, 11, 11, 46, gw, gh, 7);
    canvas_line(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 132, 11, 132, 46, gw, gh, 7);
    canvas_line(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 11, 46, 132, 46, gw, gh, 6);

    /* Side stanchion rods */
    canvas_line(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 6, 6, 11, 11, gw, gh, 2);
    canvas_line(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 137, 6, 132, 11, gw, gh, 2);
    canvas_line(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 6, 52, 11, 46, gw, gh, 3);
    canvas_line(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 137, 52, 132, 46, gw, gh, 3);

    /* Front Crossbar (x: 3..140, y: 3..6) */
    canvas_fill_rect(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 3, 2, 138, 1, gw, gh, 4);
    canvas_fill_rect(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 3, 3, 138, 1, gw, gh, 1);
    canvas_fill_rect(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 3, 4, 138, 1, gw, gh, 1);
    canvas_fill_rect(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 3, 5, 138, 1, gw, gh, 2);
    canvas_fill_rect(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 3, 6, 138, 1, gw, gh, 3);

    /* Left Front Post (x: 3..6, y: 3..52) */
    for (int y = 3; y <= 52; y++) {
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 2, y, gw, gh, 4);
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 3, y, gw, gh, 2);
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 4, y, gw, gh, 1);
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 5, y, gw, gh, 1);
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 6, y, gw, gh, 3);
    }
    /* Right Front Post (x: 137..140, y: 3..52) */
    for (int y = 3; y <= 52; y++) {
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 137, y, gw, gh, 3);
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 138, y, gw, gh, 1);
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 139, y, gw, gh, 1);
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 140, y, gw, gh, 2);
        canvas_put_px(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 141, y, gw, gh, 4);
    }

    /* Corner specular highlights */
    canvas_fill_rect(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 3, 3, 2, 2, gw, gh, 1);
    canvas_fill_rect(cbb, GOAL_BASE_TILE, GOAL_TILES_W, 139, 3, 2, 2, gw, gh, 1);

    /* Place goal tiles into SBB_BG1_GOAL */
    volatile u16 *sb = SCREENBLOCK(SBB_BG1_GOAL);
    for (int i = 0; i < 32 * 32; i++) sb[i] = 0;
    for (int ty = 0; ty < GOAL_TILES_H; ty++) {
        for (int tx = 0; tx < GOAL_TILES_W; tx++) {
            u16 tid = (u16)(GOAL_BASE_TILE + ty * GOAL_TILES_W + tx);
            sb[(GOAL_TILE_Y + ty) * 32 + (GOAL_TILE_X + tx)] = tid | (3 << 12);
        }
    }
}

static void generate_stadium_layer(void) {
    volatile u32 *cbb = CHARBLOCK_U32(CBB_STADIUM);
    const int tw = 30;
    const int th = 10; /* y = 0..79 */
    const int sw = tw * 8;
    const int sh = th * 8;

    for (int i = 0; i <= tw * th; i++) tile_clear(cbb, i);

    /* Subtle stars in upper night sky (transparent 0 lets HDMA gradient shine!) */
    static const u8 stars[][2] = {
        {42,6},{64,14},{86,5},{108,19},{132,7},{156,15},{176,4},{196,17},
        {52,24},{98,9},{144,23},{168,26},{74,21},{120,12},{190,11},{24,28}
    };
    for (int i = 0; i < 16; i++) {
        int sx = stars[i][0];
        int sy = stars[i][1];
        canvas_put_px(cbb, 1, tw, sx, sy, sw, sh, (i & 1) ? 13 : 6);
        if (i % 4 == 0) {
            canvas_put_px(cbb, 1, tw, sx - 1, sy, sw, sh, 8);
            canvas_put_px(cbb, 1, tw, sx + 1, sy, sw, sh, 8);
            canvas_put_px(cbb, 1, tw, sx, sy - 1, sw, sh, 8);
            canvas_put_px(cbb, 1, tw, sx, sy + 1, sw, sh, 8);
        }
    }

    /* Faint diagonal floodlight glow beams */
    for (int y = 12; y < 70; y++) {
        int spread = (y - 12) / 3;
        int lx = 26 + (y - 12) / 2;
        int rx = 213 - (y - 12) / 2;
        for (int dx = -spread; dx <= spread; dx += 2) {
            if (((dx + y) & 3) == 0) {
                canvas_put_px(cbb, 1, tw, lx + dx, y, sw, sh, 8);
                canvas_put_px(cbb, 1, tw, rx + dx, y, sw, sh, 8);
            }
        }
    }

    /* Distant curved stadium roof silhouette (y: 33..41) */
    for (int x = 0; x < sw; x++) {
        int dist = x - 120;
        if (dist < 0) dist = -dist;
        int roof_y = 33 + (dist * dist) / 3600;
        canvas_fill_rect(cbb, 1, tw, x, roof_y, 1, 41 - roof_y, sw, sh, 1);
        canvas_put_px(cbb, 1, tw, x, roof_y, sw, sh, 3);
        if ((x % 16) == 0) {
            canvas_fill_rect(cbb, 1, tw, x, roof_y + 2, 2, 41 - roof_y, sw, sh, 2);
        }
    }

    /* Twin steel floodlight towers (x: 12..34 and 206..228) */
    for (int side = 0; side < 2; side++) {
        int tx0 = side == 0 ? 12 : 206;
        /* Steel pylons */
        canvas_fill_rect(cbb, 1, tw, tx0 + 9, 17, 2, 24, sw, sh, 3);
        canvas_fill_rect(cbb, 1, tw, tx0 + 13, 17, 2, 24, sw, sh, 2);
        for (int y = 18; y < 40; y += 5) {
            canvas_line(cbb, 1, tw, tx0 + 9, y, tx0 + 14, y + 4, sw, sh, 3);
        }
        /* Lamp housing */
        canvas_fill_rect(cbb, 1, tw, tx0, 5, 22, 12, sw, sh, 1);
        canvas_fill_rect(cbb, 1, tw, tx0 + 1, 6, 20, 10, sw, sh, 2);
        /* Halo rim */
        canvas_fill_rect(cbb, 1, tw, tx0 + 2, 7, 18, 8, sw, sh, 7);
        /* Individual blazing lamp bulbs (5 x 2 grid) */
        for (int r = 0; r < 2; r++) {
            for (int c = 0; c < 5; c++) {
                canvas_fill_rect(cbb, 1, tw, tx0 + 3 + c * 3, 8 + r * 3, 2, 2, sw, sh, 6);
            }
        }
    }

    /* Tiered stadium stands & colorful animated spectators (y: 41..68) */
    for (int y = 41; y <= 68; y++) {
        u8 base = ((y / 3) & 1) ? 4 : 5;
        canvas_fill_rect(cbb, 1, tw, 0, y, sw, 1, sw, sh, base);
    }

    /* Vertical stadium concrete aisles */
    for (int ax = 28; ax < sw; ax += 46) {
        for (int y = 41; y <= 68; y++) {
            canvas_fill_rect(cbb, 1, tw, ax, y, 4, 1, sw, sh, 1);
            if ((y % 3) == 0) canvas_fill_rect(cbb, 1, tw, ax + 1, y, 2, 1, sw, sh, 9);
        }
    }

    /* Dense lively crowd rows (indices 10..15 pulse subtly in cheers!) */
    u32 rng = 0x5A17C93Du;
    for (int row = 0; row < 9; row++) {
        int ry = 42 + row * 3;
        for (int x = 2; x < sw - 2; x += 3) {
            if ((x % 46) >= 27 && (x % 46) <= 32) continue; /* aisle gap */
            rng = rng * 1103515245u + 12345u;
            u8 pick = (u8)((rng >> 16) % 7);
            if (pick == 6) continue; /* empty seat */
            u8 shirt = (u8)(10 + (pick % 5));
            u8 head  = ((rng >> 20) & 3) == 0 ? 13 : 15;
            int ox = (row & 1) ? 1 : 0;
            canvas_put_px(cbb, 1, tw, x + ox, ry, sw, sh, head);
            canvas_put_px(cbb, 1, tw, x + ox, ry + 1, sw, sh, shirt);
            canvas_put_px(cbb, 1, tw, x + ox + 1, ry + 1, sw, sh, shirt);
        }
    }

    /* Stadium LED advertising boards (y: 69..79) */
    canvas_fill_rect(cbb, 1, tw, 0, 68, sw, 1, sw, sh, 1);
    canvas_fill_rect(cbb, 1, tw, 0, 69, sw, 10, sw, sh, 9);
    /* Three vivid ad boards across the touchline */
    canvas_fill_rect(cbb, 1, tw, 2, 70, 74, 8, sw, sh, 10);    /* red */
    draw_tiny_str(cbb, 1, tw, 20, 72, sw, sh, "ATARI HUB", 6);

    canvas_fill_rect(cbb, 1, tw, 80, 70, 80, 8, sw, sh, 11);   /* blue */
    draw_tiny_str(cbb, 1, tw, 96, 72, sw, sh, "STELLAR KICK", 12);

    canvas_fill_rect(cbb, 1, tw, 164, 70, 74, 8, sw, sh, 14);  /* emerald */
    draw_tiny_str(cbb, 1, tw, 187, 72, sw, sh, "GBA CUP", 6);

    /* Thin glowing top & dark bottom bevel on boards */
    canvas_fill_rect(cbb, 1, tw, 0, 78, sw, 1, sw, sh, 1);
    canvas_fill_rect(cbb, 1, tw, 0, 79, sw, 1, sw, sh, 1);

    /* Write BG3 map */
    volatile u16 *sb = SCREENBLOCK(SBB_BG3_STAD);
    for (int i = 0; i < 32 * 32; i++) sb[i] = 0;
    for (int ty = 0; ty < th; ty++) {
        for (int tx = 0; tx < tw; tx++) {
            sb[ty * 32 + tx] = (u16)(1 + ty * tw + tx) | (1 << 12);
        }
    }
}

static void generate_pitch_layer(void) {
    volatile u32 *cbb = CHARBLOCK_U32(CBB_PITCH);
    const int tw = 30;
    const int th = 10; /* y = 80..159 */
    const int pw = tw * 8;
    const int ph = th * 8;

    for (int i = 0; i <= tw * th; i++) tile_clear(cbb, i);

    u32 rng = 0x92E13B5Fu;
    for (int py = 0; py < ph; py++) {
        int sy = 80 + py;
        /* Dark horizon lip meeting ad-boards */
        if (sy < 83) {
            canvas_fill_rect(cbb, 1, tw, 0, py, pw, 1, pw, ph, 9);
            continue;
        }
        /* Foreshortened horizontal mowing band */
        int band_h = 0;
        if (sy < 92) band_h = 0;
        else if (sy < 103) band_h = 1;
        else if (sy < 118) band_h = 2;
        else if (sy < 137) band_h = 3;
        else band_h = 4;

        for (int px = 0; px < pw; px++) {
            /* Subtle fanning vertical lawn stripes converging toward (120, -20) */
            int rel_x = px - 120;
            int depth = sy - 20;
            int stripe_val = (rel_x * 48) / depth;
            int checker = ((stripe_val >> 3) + band_h) & 1;

            u8 col;
            if (sy < 88) {
                col = checker ? 2 : 1;
            } else if (sy < 110) {
                col = checker ? 4 : 2;
            } else if (sy < 136) {
                col = checker ? 5 : 3;
            } else {
                col = checker ? 5 : 4;
            }

            /* Subtle organic grass noise */
            rng = rng * 1103515245u + 12345u;
            if ((rng & 0x1F) == 0 && col < 5) col++;
            else if ((rng & 0x3F) == 1 && col > 2) col--;

            canvas_put_px(cbb, 1, tw, px, py, pw, ph, col);
        }
    }

    /* Crisp white perspective pitch markings (relative to py = sy - 80) */
    /* Goal line at sy = 84 (py = 4) */
    canvas_fill_rect(cbb, 1, tw, 0, 4, pw, 1, pw, ph, 7);
    canvas_fill_rect(cbb, 1, tw, 0, 5, pw, 1, pw, ph, 8);

    /* 6-yard goal box */
    canvas_line(cbb, 1, tw, 52, 4, 40, 21, pw, ph, 7);
    canvas_line(cbb, 1, tw, 188, 4, 200, 21, pw, ph, 7);
    canvas_fill_rect(cbb, 1, tw, 40, 21, 161, 1, pw, ph, 7);

    /* 18-yard penalty box */
    canvas_line(cbb, 1, tw, 34, 4, 2, 72, pw, ph, 7);
    canvas_line(cbb, 1, tw, 206, 4, 238, 72, pw, ph, 7);
    canvas_fill_rect(cbb, 1, tw, 2, 72, 237, 1, pw, ph, 7);
    canvas_fill_rect(cbb, 1, tw, 2, 73, 237, 1, pw, ph, 8);

    /* Subtle penalty arc curving cleanly down past the bottom edge */
    for (int dx = -28; dx <= 28; dx++) {
        int dy = (28 * 28 - dx * dx) / 110;
        if (dy > 0) {
            canvas_put_px(cbb, 1, tw, 120 + dx, 72 + dy, pw, ph, 7);
        }
    }

    /* Crisp oval penalty spot at (120, 134) -> py = 54 */
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -4; dx <= 4; dx++) {
            int d = dx * dx * 2 + dy * dy * 8;
            if (d <= 32) {
                canvas_put_px(cbb, 1, tw, 120 + dx, 54 + dy, pw, ph, d <= 18 ? 7 : 8);
            }
        }
    }

    /* Write BG2 map */
    volatile u16 *sb = SCREENBLOCK(SBB_BG2_PITCH);
    for (int i = 0; i < 32 * 32; i++) sb[i] = 0;
    for (int ty = 0; ty < th; ty++) {
        for (int tx = 0; tx < tw; tx++) {
            sb[(10 + ty) * 32 + tx] = (u16)(1 + ty * tw + tx) | (2 << 12);
        }
    }
}

static void generate_obj_sprites(void) {
    /* 1. 16x16 Classic Soccer Ball (OBJ_TILE_BALL = 0) */
    spr_clear(OBJ_TILE_BALL, 4);
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int dx = x * 2 - 15;
            int dy = y * 2 - 15;
            int d2 = dx * dx + dy * dy;
            if (d2 > 225) continue;
            u8 col = 1;
            if (d2 > 180) col = 4;            /* crisp dark rim */
            else if (dx + dy > 10) col = 3;   /* bottom-right shade */
            else if (dx + dy > 2) col = 2;    /* mid shade */
            else if (dx < -4 && dy < -4) col = 6; /* specular gleam */

            /* Classic pentagon patches */
            if (dx * dx + dy * dy < 20) col = 4;
            if ((dx + 9) * (dx + 9) + (dy - 4) * (dy - 4) < 16) col = 4;
            if ((dx - 9) * (dx - 9) + (dy - 4) * (dy - 4) < 16) col = 4;
            if ((dx + 3) * (dx + 3) + (dy + 10) * (dy + 10) < 16) col = 4;
            if ((dx - 4) * (dx - 4) + (dy - 10) * (dy - 10) < 14) col = 4;

            spr_put_px(OBJ_TILE_BALL, 2, x, y, 16, 16, col);
        }
    }

    /* 2. 16x8 Translucent Ground Shadow (OBJ_TILE_SHADOW = 4) */
    spr_clear(OBJ_TILE_SHADOW, 2);
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 16; x++) {
            int dx = x * 2 - 15;
            int dy = y * 2 - 7;
            if (dx * dx + dy * dy * 4 <= 210) {
                spr_put_px(OBJ_TILE_SHADOW, 2, x, y, 16, 8, 5);
            }
        }
    }

    /* 3. 16x16 Pulsing Target Reticle (OBJ_TILE_RETICLE = 8) */
    spr_clear(OBJ_TILE_RETICLE, 4);
    for (int i = 0; i < 4; i++) {
        /* Top-left corner */
        spr_put_px(OBJ_TILE_RETICLE, 2, i, 0, 16, 16, 2);
        spr_put_px(OBJ_TILE_RETICLE, 2, 0, i, 16, 16, 2);
        /* Top-right corner */
        spr_put_px(OBJ_TILE_RETICLE, 2, 15 - i, 0, 16, 16, 2);
        spr_put_px(OBJ_TILE_RETICLE, 2, 15, i, 16, 16, 2);
        /* Bottom-left */
        spr_put_px(OBJ_TILE_RETICLE, 2, i, 15, 16, 16, 2);
        spr_put_px(OBJ_TILE_RETICLE, 2, 0, 15 - i, 16, 16, 2);
        /* Bottom-right */
        spr_put_px(OBJ_TILE_RETICLE, 2, 15 - i, 15, 16, 16, 2);
        spr_put_px(OBJ_TILE_RETICLE, 2, 15, 15 - i, 16, 16, 2);
    }
    /* Crisp center ring */
    spr_put_px(OBJ_TILE_RETICLE, 2, 7, 7, 16, 16, 1);
    spr_put_px(OBJ_TILE_RETICLE, 2, 8, 7, 16, 16, 1);
    spr_put_px(OBJ_TILE_RETICLE, 2, 7, 8, 16, 16, 1);
    spr_put_px(OBJ_TILE_RETICLE, 2, 8, 8, 16, 16, 1);
    spr_put_px(OBJ_TILE_RETICLE, 2, 7, 4, 16, 16, 3);
    spr_put_px(OBJ_TILE_RETICLE, 2, 7, 11, 16, 16, 3);
    spr_put_px(OBJ_TILE_RETICLE, 2, 4, 7, 16, 16, 3);
    spr_put_px(OBJ_TILE_RETICLE, 2, 11, 7, 16, 16, 3);

    /* 4. 8x8 FX Particles (tiles 12..15) */
    spr_clear(OBJ_TILE_PARTICLE, 4);
    /* Confetti square */
    spr_fill_rect(OBJ_TILE_PARTICLE, 1, 2, 2, 4, 4, 8, 8, 1);
    /* Spark star */
    spr_fill_rect(OBJ_TILE_SPARK, 1, 3, 1, 2, 6, 8, 8, 5);
    spr_fill_rect(OBJ_TILE_SPARK, 1, 1, 3, 6, 2, 8, 8, 5);
    spr_fill_rect(OBJ_TILE_SPARK, 1, 3, 3, 2, 2, 8, 8, 1);
    /* Turf puff */
    spr_fill_rect(OBJ_TILE_PUFF, 1, 2, 2, 4, 4, 8, 8, 6);
    spr_fill_rect(OBJ_TILE_PUFF, 1, 1, 3, 6, 2, 8, 8, 6);
    /* Curve chevron arrow pointing RIGHT */
    for (int i = 0; i < 4; i++) {
        spr_put_px(OBJ_TILE_ARROW, 1, 2 + i, 1 + i, 8, 8, 4);
        spr_put_px(OBJ_TILE_ARROW, 1, 3 + i, 1 + i, 8, 8, 1);
        spr_put_px(OBJ_TILE_ARROW, 1, 2 + i, 6 - i, 8, 8, 4);
        spr_put_px(OBJ_TILE_ARROW, 1, 3 + i, 6 - i, 8, 8, 1);
    }

    /* 5. Goalkeeper 32x32 Frames (6 frames x 16 tiles) */
    for (int f = 0; f < 6; f++) {
        int b = OBJ_TILE_GK_BASE + f * 16;
        spr_clear(b, 16);
        if (f == 0 || f == 1) {
            /* READY_1 / READY_2 bouncing athletic stance */
            int bob = (f == 1) ? 2 : 0;
            /* Head & hair */
            spr_fill_rect(b, 4, 13, 3 + bob, 6, 6, 32, 32, 5);
            spr_fill_rect(b, 4, 13, 2 + bob, 6, 2, 32, 32, 6);
            /* Torso jersey */
            spr_fill_rect(b, 4, 11, 9 + bob, 10, 9, 32, 32, 2);
            spr_fill_rect(b, 4, 11, 14 + bob, 10, 4, 32, 32, 3);
            /* Outstretched arms & teal gloves */
            spr_fill_rect(b, 4, 5, 11 + bob, 6, 3, 32, 32, 2);
            spr_fill_rect(b, 4, 21, 11 + bob, 6, 3, 32, 32, 2);
            spr_fill_rect(b, 4, 3, 10 + bob, 4, 4, 32, 32, 7);
            spr_fill_rect(b, 4, 25, 10 + bob, 4, 4, 32, 32, 7);
            /* Shorts */
            spr_fill_rect(b, 4, 11, 18 + bob, 10, 4, 32, 32, 4);
            /* Wide bent legs & boots */
            spr_fill_rect(b, 4, 10, 22, 4, 6, 32, 32, 5);
            spr_fill_rect(b, 4, 18, 22, 4, 6, 32, 32, 5);
            spr_fill_rect(b, 4, 9, 25, 4, 4, 32, 32, 8);
            spr_fill_rect(b, 4, 19, 25, 4, 4, 32, 32, 8);
            spr_fill_rect(b, 4, 8, 29, 5, 2, 32, 32, 9);
            spr_fill_rect(b, 4, 19, 29, 5, 2, 32, 32, 9);
        } else if (f == 2) {
            /* DIVE_HIGH (diving UP-LEFT, HFLIP for RIGHT) */
            /* Outstretched arms & gloves */
            spr_fill_rect(b, 4, 2, 4, 5, 5, 32, 32, 7);
            spr_fill_rect(b, 4, 5, 8, 8, 4, 32, 32, 2);
            /* Head */
            spr_fill_rect(b, 4, 9, 5, 5, 5, 32, 32, 5);
            spr_fill_rect(b, 4, 9, 4, 5, 2, 32, 32, 6);
            /* Diagonal torso */
            spr_fill_rect(b, 4, 11, 10, 10, 6, 32, 32, 2);
            spr_fill_rect(b, 4, 13, 13, 8, 4, 32, 32, 3);
            /* Shorts */
            spr_fill_rect(b, 4, 19, 14, 6, 5, 32, 32, 4);
            /* Trailing flying legs & boots */
            spr_fill_rect(b, 4, 23, 16, 6, 3, 32, 32, 5);
            spr_fill_rect(b, 4, 23, 20, 6, 3, 32, 32, 8);
            spr_fill_rect(b, 4, 28, 17, 3, 4, 32, 32, 9);
            spr_fill_rect(b, 4, 28, 22, 3, 3, 32, 32, 9);
        } else if (f == 3) {
            /* DIVE_LOW (skimming ground LEFT, HFLIP for RIGHT) */
            spr_fill_rect(b, 4, 1, 20, 5, 5, 32, 32, 7);
            spr_fill_rect(b, 4, 5, 21, 7, 4, 32, 32, 2);
            spr_fill_rect(b, 4, 9, 16, 5, 5, 32, 32, 5);
            spr_fill_rect(b, 4, 9, 15, 5, 2, 32, 32, 6);
            spr_fill_rect(b, 4, 11, 20, 11, 6, 32, 32, 2);
            spr_fill_rect(b, 4, 11, 23, 11, 3, 32, 32, 3);
            spr_fill_rect(b, 4, 21, 21, 6, 5, 32, 32, 4);
            spr_fill_rect(b, 4, 25, 23, 5, 3, 32, 32, 8);
            spr_fill_rect(b, 4, 29, 23, 2, 4, 32, 32, 9);
        } else if (f == 4) {
            /* CENTER_SAVE (upright reaching high!) */
            spr_fill_rect(b, 4, 10, 1, 4, 4, 32, 32, 7);
            spr_fill_rect(b, 4, 18, 1, 4, 4, 32, 32, 7);
            spr_fill_rect(b, 4, 11, 5, 3, 6, 32, 32, 2);
            spr_fill_rect(b, 4, 18, 5, 3, 6, 32, 32, 2);
            spr_fill_rect(b, 4, 13, 6, 6, 5, 32, 32, 5);
            spr_fill_rect(b, 4, 13, 5, 6, 2, 32, 32, 6);
            spr_fill_rect(b, 4, 12, 11, 8, 8, 32, 32, 2);
            spr_fill_rect(b, 4, 12, 19, 8, 4, 32, 32, 4);
            spr_fill_rect(b, 4, 12, 23, 3, 6, 32, 32, 8);
            spr_fill_rect(b, 4, 17, 23, 3, 6, 32, 32, 8);
            spr_fill_rect(b, 4, 11, 29, 4, 2, 32, 32, 9);
            spr_fill_rect(b, 4, 17, 29, 4, 2, 32, 32, 9);
        } else {
            /* CELEBRATE (fists pumping) */
            spr_fill_rect(b, 4, 6, 4, 4, 4, 32, 32, 7);
            spr_fill_rect(b, 4, 22, 4, 4, 4, 32, 32, 7);
            spr_fill_rect(b, 4, 8, 8, 4, 6, 32, 32, 2);
            spr_fill_rect(b, 4, 20, 8, 4, 6, 32, 32, 2);
            spr_fill_rect(b, 4, 13, 4, 6, 6, 32, 32, 5);
            spr_fill_rect(b, 4, 13, 3, 6, 2, 32, 32, 6);
            spr_fill_rect(b, 4, 11, 10, 10, 9, 32, 32, 2);
            spr_fill_rect(b, 4, 11, 19, 10, 4, 32, 32, 4);
            spr_fill_rect(b, 4, 11, 23, 4, 6, 32, 32, 8);
            spr_fill_rect(b, 4, 17, 23, 4, 6, 32, 32, 8);
            spr_fill_rect(b, 4, 10, 29, 5, 2, 32, 32, 9);
            spr_fill_rect(b, 4, 17, 29, 5, 2, 32, 32, 9);
        }
    }

    /* 6. Striker 32x32 Frames (3 frames x 16 tiles, back/3-4 broadcast view!) */
    for (int f = 0; f < 3; f++) {
        int b = OBJ_TILE_STR_BASE + f * 16;
        spr_clear(b, 16);
        int tilt = (f == 2) ? 2 : (f == 1 ? 1 : 0);
        /* Head & hair */
        spr_fill_rect(b, 4, 13 - tilt, 2, 6, 6, 32, 32, 6);
        spr_fill_rect(b, 4, 14 - tilt, 6, 4, 2, 32, 32, 5);
        /* Back torso jersey + trim stripe */
        spr_fill_rect(b, 4, 10 - tilt, 8, 12, 10, 32, 32, 2);
        spr_fill_rect(b, 4, 10 - tilt, 15, 12, 3, 32, 32, 3);
        spr_fill_rect(b, 4, 15 - tilt, 10, 2, 5, 32, 32, 8); /* jersey # stripe */
        /* Arms */
        if (f == 2) {
            /* Dynamic balance arms on follow-through */
            spr_fill_rect(b, 4, 4, 9, 6, 3, 32, 32, 2);
            spr_fill_rect(b, 4, 3, 12, 3, 3, 32, 32, 5);
            spr_fill_rect(b, 4, 20, 7, 6, 3, 32, 32, 2);
            spr_fill_rect(b, 4, 25, 5, 3, 3, 32, 32, 5);
        } else {
            spr_fill_rect(b, 4, 7 - tilt, 9, 3, 6, 32, 32, 2);
            spr_fill_rect(b, 4, 22 - tilt, 9 + f, 3, 6, 32, 32, 2);
            spr_fill_rect(b, 4, 7 - tilt, 15, 3, 2, 32, 32, 5);
            spr_fill_rect(b, 4, 22 - tilt, 15 + f, 3, 2, 32, 32, 5);
        }
        /* Shorts */
        spr_fill_rect(b, 4, 10 - tilt, 18, 12, 5, 32, 32, 4);
        spr_fill_rect(b, 4, 15 - tilt, 20, 2, 3, 32, 32, 9);
        /* Legs, socks & boots */
        if (f == 0) {
            /* Stance */
            spr_fill_rect(b, 4, 11, 23, 4, 4, 32, 32, 5);
            spr_fill_rect(b, 4, 17, 23, 4, 4, 32, 32, 5);
            spr_fill_rect(b, 4, 11, 26, 4, 4, 32, 32, 7);
            spr_fill_rect(b, 4, 17, 26, 4, 4, 32, 32, 7);
            spr_fill_rect(b, 4, 10, 30, 5, 2, 32, 32, 8);
            spr_fill_rect(b, 4, 17, 30, 5, 2, 32, 32, 8);
        } else if (f == 1) {
            /* Run stride */
            spr_fill_rect(b, 4, 9, 23, 4, 5, 32, 32, 7);
            spr_fill_rect(b, 4, 18, 22, 4, 4, 32, 32, 7);
            spr_fill_rect(b, 4, 8, 28, 5, 2, 32, 32, 8);
            spr_fill_rect(b, 4, 19, 26, 5, 2, 32, 32, 8);
        } else {
            /* Kick follow-through! */
            spr_fill_rect(b, 4, 10, 23, 4, 6, 32, 32, 7);
            spr_fill_rect(b, 4, 9, 29, 5, 2, 32, 32, 8);
            spr_fill_rect(b, 4, 18, 20, 6, 4, 32, 32, 5);
            spr_fill_rect(b, 4, 22, 18, 5, 4, 32, 32, 7);
            spr_fill_rect(b, 4, 24, 16, 4, 3, 32, 32, 8);
        }
    }
}

#endif
