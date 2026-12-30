#include "gba_regs.h"
#include "sprites.h"
#include "levels.h"

/* Screenblock assignments (Mode 0, all 4 BGs active) */
#define SBB_BG3_FAR   27   /* 32x32 far clouds / mountains / moon / stars (Prio 3) */
#define SBB_BG2_MID   28   /* 32x32 midground hills / trees / castle (Prio 2) */
#define SBB_BG1_MAP   29   /* 64x32 sliding level map using SBB 29 & 30 (Prio 1) */
#define SBB_BG0_HUD   31   /* 32x32 HUD & text banners (Prio 0) */

/* Fixed-point scale (8 bits = 256 per pixel) */
#define FP_SHIFT       8
#define FP_ONE         (1 << FP_SHIFT)

/* Physics tuning */
#define MAX_SPD_NORM   410
#define MAX_SPD_PWR    470
#define ACCEL          46
#define FRICTION       38
#define GRAVITY        34
#define MAX_FALL       1024
#define JUMP_NORM      -735
#define JUMP_PWR       -835

/* Particle FX pool */
#define MAX_PARTICLES  16
enum {
    PT_DUST  = 0,
    PT_SPARK = 1,
    PT_STAR  = 2
};

/* Game states */
enum {
    STATE_TITLE = 0,
    STATE_PLAYING,
    STATE_STAGE_CLEAR,
    STATE_VICTORY,
    STATE_GAMEOVER
};

typedef struct {
    s32 x, y;      /* 8.8 fixed-point */
    s32 vx, vy;
    s8  facing;    /* +1 right, -1 left */
    u8  on_ground;
    u8  coyote;
    u8  jump_buf;
    u8  power;     /* 0=normal, 1=green apple, 2=red apple */
    u8  hp;
    u8  invuln;
    u8  shoot_cd;
    u8  anim;
} Player;

typedef struct {
    u8  active;
    u8  type;
    s32 x, y;
    s32 min_x, max_x;
    s32 base_y;
    s32 vx;
    u8  phase;
    u8  alive;
} Enemy;

typedef struct {
    u8  active;
    u8  type;
    s32 x, y;
    s32 vy;
    u8  from_block;
} Item;

typedef struct {
    u8  active;
    s32 x, y;
    s32 vx, vy;
    u8  life;
} Fireball;

typedef struct {
    u8  active;
    u8  type;
    s32 x, y;
    s32 vx, vy;
    u8  life;
} Particle;

static u8  g_map[MAP_H][MAP_W];
static u16 g_sky_lut[162];
static u32 g_rng = 0x13579BDFu;

static int g_state = STATE_TITLE;
static int g_level = 0;
static int g_score = 0;
static int g_frame = 0;
static int g_state_timer = 0;
static int g_cam_x = 0;
static int g_loaded_col_l = -1;
static int g_loaded_col_r = -1;

static u16 g_keys_now = 0;
static u16 g_keys_prev = 0;

static Player   g_player;
static Enemy    g_enemies[MAX_ENEMIES];
static Item     g_items[MAX_ITEMS];
static Fireball g_fireballs[2];
static Particle g_particles[MAX_PARTICLES];

static inline int key_down(u16 k)    { return (g_keys_now & k) != 0; }
static inline int key_pressed(u16 k) { return ((g_keys_now & k) != 0) && ((g_keys_prev & k) == 0); }

static inline u32 rng_next(void) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return g_rng;
}

/* ======================== SOUND (PSG) ======================== */
static void sound_init(void) {
    REG_SOUNDCNT_X = 0x0080; /* enable master sound */
    REG_SOUNDCNT_L = 0x1177; /* ch1 left+right, full volume */
    REG_SOUNDCNT_H = 0x0002; /* PSG volume 100% */
}

static void sfx_tone(u16 sweep, u16 env, u16 freq) {
    REG_SOUND1CNT_L = sweep;
    REG_SOUND1CNT_H = env;
    REG_SOUND1CNT_X = (u16)(freq | 0x8000);
}

static void sfx_jump(void)     { sfx_tone(0x0016, 0xC280, 1250); }
static void sfx_stomp(void)    { sfx_tone(0x001A, 0xD180, 1000); }
static void sfx_star(void)     { sfx_tone(0x0012, 0xC280, 1550); }
static void sfx_power(void)    { sfx_tone(0x0024, 0xE380, 1180); }
static void sfx_fire(void)     { sfx_tone(0x001D, 0xB140, 1650); }
static void sfx_hurt(void)     { sfx_tone(0x002E, 0xE280, 620);  }
static void sfx_clear(void)    { sfx_tone(0x0033, 0xF580, 1300); }

/* ======================== HDMA SKY GRADIENT ======================== */
static u16 lerp_rgb15(u16 a, u16 b, int t) {
    int inv = 256 - t;
    int ar = a & 31, ag = (a >> 5) & 31, ab = (a >> 10) & 31;
    int br = b & 31, bg = (b >> 5) & 31, bb = (b >> 10) & 31;
    int r = (ar * inv + br * t) >> 8;
    int g = (ag * inv + bg * t) >> 8;
    int bl = (ab * inv + bb * t) >> 8;
    return RGB15(r, g, bl);
}

static void build_sky_gradient(u16 top, u16 mid, u16 bot) {
    for (int y = 0; y < 160; y++) {
        if (y < 96) {
            /* 0..95 -> t in 0..256 without integer division */
            int t = (y * 690) >> 8;
            if (t > 256) t = 256;
            g_sky_lut[y] = lerp_rgb15(top, mid, t);
        } else {
            /* 96..159 -> t in 0..256 without integer division */
            int j = y - 96;
            int t = (j * 1040) >> 8;
            if (t > 256) t = 256;
            g_sky_lut[y] = lerp_rgb15(mid, bot, t);
        }
    }
    g_sky_lut[160] = bot;
    g_sky_lut[161] = bot;
}

/* ======================== PALETTES ======================== */
static void apply_level_palette(int lvl_idx) {
    const LevelDef *lv = &LEVELS[lvl_idx];
    build_sky_gradient(lv->sky_top, lv->sky_mid, lv->sky_bot);
    BG_PALETTE[0] = g_sky_lut[0];

    /* BG Bank 0: Grass, Dirt & Stone Floor */
    BG_PALETTE[0 * 16 + 1]  = RGB15(2, 2, 3);
    BG_PALETTE[0 * 16 + 2]  = lv->grass_hi;
    BG_PALETTE[0 * 16 + 3]  = lerp_rgb15(lv->grass_hi, lv->grass_sh, 96);
    BG_PALETTE[0 * 16 + 4]  = lv->grass_sh;
    BG_PALETTE[0 * 16 + 5]  = lerp_rgb15(lv->grass_sh, RGB15(1, 2, 2), 110);
    BG_PALETTE[0 * 16 + 6]  = lv->dirt_hi;
    BG_PALETTE[0 * 16 + 7]  = lv->dirt_main;
    BG_PALETTE[0 * 16 + 8]  = lv->dirt_dark;
    BG_PALETTE[0 * 16 + 9]  = lerp_rgb15(lv->dirt_dark, RGB15(1, 1, 2), 120);
    BG_PALETTE[0 * 16 + 10] = lerp_rgb15(lv->dirt_hi, lv->grass_hi, 64);
    BG_PALETTE[0 * 16 + 11] = lerp_rgb15(lv->wood_hi, RGB15(28, 30, 31), 90);
    BG_PALETTE[0 * 16 + 12] = lv->wood_main;
    BG_PALETTE[0 * 16 + 13] = lv->wood_dark;
    BG_PALETTE[0 * 16 + 14] = RGB15(2, 2, 5);
    BG_PALETTE[0 * 16 + 15] = lerp_rgb15(lv->grass_hi, RGB15(31, 31, 28), 110);

    /* BG Bank 1: Brick, Wood & Stone Platforms */
    BG_PALETTE[1 * 16 + 1]  = RGB15(3, 2, 2);
    if (lvl_idx == 2) {
        BG_PALETTE[1 * 16 + 2]  = RGB15(16, 18, 26);
        BG_PALETTE[1 * 16 + 3]  = RGB15(11, 13, 20);
        BG_PALETTE[1 * 16 + 4]  = RGB15(7, 8, 14);
        BG_PALETTE[1 * 16 + 5]  = RGB15(13, 16, 23);
    } else if (lvl_idx == 1) {
        BG_PALETTE[1 * 16 + 2]  = RGB15(27, 13, 7);
        BG_PALETTE[1 * 16 + 3]  = RGB15(20, 8, 4);
        BG_PALETTE[1 * 16 + 4]  = RGB15(13, 4, 2);
        BG_PALETTE[1 * 16 + 5]  = RGB15(24, 10, 5);
    } else {
        BG_PALETTE[1 * 16 + 2]  = RGB15(29, 14, 9);
        BG_PALETTE[1 * 16 + 3]  = RGB15(22, 9, 5);
        BG_PALETTE[1 * 16 + 4]  = RGB15(14, 5, 3);
        BG_PALETTE[1 * 16 + 5]  = RGB15(25, 11, 6);
    }
    BG_PALETTE[1 * 16 + 6]  = lv->wood_hi;
    BG_PALETTE[1 * 16 + 7]  = lv->wood_main;
    BG_PALETTE[1 * 16 + 8]  = lv->wood_dark;
    BG_PALETTE[1 * 16 + 9]  = lerp_rgb15(lv->wood_dark, RGB15(1, 1, 1), 110);
    BG_PALETTE[1 * 16 + 10] = lerp_rgb15(lv->wood_hi, RGB15(29, 30, 31), 80);
    BG_PALETTE[1 * 16 + 11] = lv->wood_main;
    BG_PALETTE[1 * 16 + 12] = lv->wood_dark;
    BG_PALETTE[1 * 16 + 13] = lv->grass_sh;
    BG_PALETTE[1 * 16 + 14] = RGB15(26, 27, 30);
    BG_PALETTE[1 * 16 + 15] = RGB15(31, 29, 22);

    /* BG Bank 2: ? Block, Used Block & Finish Flag */
    BG_PALETTE[2 * 16 + 1]  = RGB15(4, 2, 1);
    BG_PALETTE[2 * 16 + 2]  = RGB15(31, 31, 22);
    BG_PALETTE[2 * 16 + 3]  = RGB15(31, 27, 7);
    BG_PALETTE[2 * 16 + 4]  = RGB15(29, 21, 3);
    BG_PALETTE[2 * 16 + 5]  = RGB15(22, 13, 1);
    BG_PALETTE[2 * 16 + 6]  = RGB15(14, 8, 1);
    BG_PALETTE[2 * 16 + 7]  = RGB15(18, 15, 13);
    BG_PALETTE[2 * 16 + 8]  = RGB15(12, 10, 9);
    BG_PALETTE[2 * 16 + 9]  = RGB15(7, 6, 5);
    BG_PALETTE[2 * 16 + 10] = RGB15(30, 31, 31);
    BG_PALETTE[2 * 16 + 11] = RGB15(18, 20, 23);
    BG_PALETTE[2 * 16 + 12] = RGB15(9, 10, 13);
    BG_PALETTE[2 * 16 + 13] = RGB15(31, 12, 9);
    BG_PALETTE[2 * 16 + 14] = RGB15(28, 5, 4);
    BG_PALETTE[2 * 16 + 15] = RGB15(18, 2, 2);

    /* BG Bank 3: Level Props (Bushes, Flowers, Fences, Torches) */
    BG_PALETTE[3 * 16 + 1]  = RGB15(2, 3, 2);
    BG_PALETTE[3 * 16 + 2]  = lv->prop_hi;
    BG_PALETTE[3 * 16 + 3]  = lv->prop_mid;
    BG_PALETTE[3 * 16 + 4]  = lv->prop_dark;
    BG_PALETTE[3 * 16 + 5]  = lv->grass_sh;
    BG_PALETTE[3 * 16 + 6]  = lv->wood_hi;
    BG_PALETTE[3 * 16 + 7]  = lv->wood_main;
    BG_PALETTE[3 * 16 + 8]  = lv->wood_dark;
    BG_PALETTE[3 * 16 + 9]  = lv->flower_col;
    BG_PALETTE[3 * 16 + 10] = RGB15(31, 31, 29);
    BG_PALETTE[3 * 16 + 11] = RGB15(31, 25, 5);
    BG_PALETTE[3 * 16 + 12] = RGB15(9, 7, 8);
    BG_PALETTE[3 * 16 + 13] = RGB15(31, 12, 2);
    BG_PALETTE[3 * 16 + 14] = RGB15(31, 25, 5);
    BG_PALETTE[3 * 16 + 15] = RGB15(31, 31, 25);

    /* BG Bank 4: BG2 Midground Parallax (Hills, Trees, Castle) */
    BG_PALETTE[4 * 16 + 1]  = lv->hill_dark;
    BG_PALETTE[4 * 16 + 2]  = lv->hill_hi;
    BG_PALETTE[4 * 16 + 3]  = lv->hill_mid;
    BG_PALETTE[4 * 16 + 4]  = lv->hill_dark;
    BG_PALETTE[4 * 16 + 5]  = lerp_rgb15(lv->prop_hi, lv->hill_hi, 120);
    BG_PALETTE[4 * 16 + 6]  = lerp_rgb15(lv->prop_mid, lv->hill_mid, 120);
    BG_PALETTE[4 * 16 + 7]  = lerp_rgb15(lv->wood_dark, lv->hill_dark, 110);
    BG_PALETTE[4 * 16 + 8]  = lv->hill_mid;
    BG_PALETTE[4 * 16 + 9]  = lv->hill_dark;
    BG_PALETTE[4 * 16 + 10] = lv->hill_hi;
    BG_PALETTE[4 * 16 + 11] = RGB15(31, 25, 10);
    BG_PALETTE[4 * 16 + 12] = RGB15(26, 15, 4);

    /* BG Bank 5: BG3 Far Parallax (Clouds, Mountains, Moon, Stars) */
    BG_PALETTE[5 * 16 + 1]  = lv->mtn_dark;
    BG_PALETTE[5 * 16 + 2]  = lv->mtn_hi;
    BG_PALETTE[5 * 16 + 3]  = lv->mtn_dark;
    BG_PALETTE[5 * 16 + 4]  = lv->is_night ? RGB15(17, 21, 30) : lerp_rgb15(lv->mtn_hi, lv->cloud_hi, 140);
    BG_PALETTE[5 * 16 + 5]  = lv->cloud_hi;
    BG_PALETTE[5 * 16 + 6]  = lerp_rgb15(lv->cloud_hi, lv->cloud_sh, 110);
    BG_PALETTE[5 * 16 + 7]  = lv->cloud_sh;
    BG_PALETTE[5 * 16 + 8]  = RGB15(31, 31, 26);
    BG_PALETTE[5 * 16 + 9]  = RGB15(28, 28, 21);
    BG_PALETTE[5 * 16 + 10] = RGB15(19, 20, 17);
    BG_PALETTE[5 * 16 + 11] = RGB15(31, 31, 30);
    BG_PALETTE[5 * 16 + 12] = RGB15(19, 23, 31);

    /* BG Bank 6: HUD White */
    BG_PALETTE[6 * 16 + 1] = RGB15(2, 2, 4);
    BG_PALETTE[6 * 16 + 2] = RGB15(31, 31, 30);
    BG_PALETTE[6 * 16 + 3] = RGB15(2, 3, 7);
    BG_PALETTE[6 * 16 + 4] = RGB15(8, 12, 20);

    /* BG Bank 7: HUD Green */
    BG_PALETTE[7 * 16 + 1] = RGB15(1, 4, 2);
    BG_PALETTE[7 * 16 + 2] = RGB15(11, 31, 11);

    /* BG Bank 8: HUD Red/Amber */
    BG_PALETTE[8 * 16 + 1] = RGB15(5, 1, 1);
    BG_PALETTE[8 * 16 + 2] = RGB15(31, 11, 7);

    /* BG Bank 9: HUD Gold */
    BG_PALETTE[9 * 16 + 1] = RGB15(6, 3, 1);
    BG_PALETTE[9 * 16 + 2] = RGB15(31, 26, 6);
}

/* Per-tile BG1 palette bank */
static u8 tile_palbank(u8 tid) {
    if (tid == T_BRICK || tid == T_WOOD || tid == T_STONE) return 1;
    if (tid == T_QBLOCK || tid == T_QUSED || tid == T_FLAG_POLE || tid == T_FLAG_TOP) return 2;
    if (tid >= T_BUSH_L && tid <= T_TORCH) return 3;
    return 0;
}

/* ======================== HUD & TEXT ======================== */
static void hud_clear(void) {
    volatile u16 *sb = SCREENBLOCK(SBB_BG0_HUD);
    for (int i = 0; i < 32 * 32; i++) sb[i] = 0;
}

static void hud_print(int tx, int ty, const char *s, int palbank) {
    volatile u16 *sb = SCREENBLOCK(SBB_BG0_HUD);
    u16 attr = (u16)(palbank << 12);
    for (int i = 0; s[i] != '\0'; i++) {
        int x = tx + i;
        if (x < 0 || x >= 30 || ty < 0 || ty >= 20) continue;
        int tid = char_to_tile(s[i]);
        sb[ty * 32 + x] = tid ? (u16)(tid | attr) : 0;
    }
}

static void hud_print_num(int tx, int ty, int val, int digits, int palbank) {
    char buf[12];
    if (val < 0) val = 0;
    static const int POW10[5] = {10000, 1000, 100, 10, 1};
    int start = 5 - digits;
    if (start < 0) start = 0;
    for (int i = 0; i < digits; i++) {
        int place = POW10[start + i];
        int d = 0;
        while (val >= place) { val -= place; d++; }
        buf[i] = (char)('0' + d);
    }
    buf[digits] = '\0';
    hud_print(tx, ty, buf, palbank);
}

static void update_hud(void) {
    /* Stage number + name (Pal 9 gold & Pal 6 white) */
    hud_print_num(1, 0, g_level + 1, 1, 9);
    hud_print(2, 0, "-", 6);
    hud_print(3, 0, LEVELS[g_level].name, 6);

    /* Power badge */
    if (g_player.power == 2) {
        hud_print(10, 0, "RED!", 8);
    } else if (g_player.power == 1) {
        hud_print(10, 0, "GRN ", 7);
    } else {
        hud_print(10, 0, "NORM", 6);
    }

    /* Hearts */
    for (int i = 0; i < 3; i++) {
        hud_print(15 + i, 0, (i < g_player.hp) ? "@" : " ", 8);
    }

    /* Score */
    hud_print(19, 0, "SC:", 6);
    hud_print_num(22, 0, g_score, 5, 9);
}

/* ======================== PARALLAX BGs (BG2 & BG3) ======================== */
static void place_cloud(volatile u16 *sb, int cx, int cy, u16 pal) {
    sb[((cy - 1) & 31) * 32 + ((cx + 1) & 31)] = (u16)(T_CLOUD_TL | pal);
    sb[((cy - 1) & 31) * 32 + ((cx + 2) & 31)] = (u16)(T_CLOUD_TR | pal);
    sb[(cy & 31) * 32 + (cx & 31)]             = (u16)(T_CLOUD_L  | pal);
    sb[(cy & 31) * 32 + ((cx + 1) & 31)]       = (u16)(T_CLOUD_M  | pal);
    sb[(cy & 31) * 32 + ((cx + 2) & 31)]       = (u16)(T_CLOUD_M  | pal);
    sb[(cy & 31) * 32 + ((cx + 3) & 31)]       = (u16)(T_CLOUD_R  | pal);
}

static void place_mountain(volatile u16 *sb, int peak_x, int peak_y, int bottom_y, u16 pal) {
    sb[peak_y * 32 + (peak_x & 31)] = (u16)(T_MTN_PEAK | pal);
    int w = 1;
    for (int y = peak_y + 1; y <= bottom_y; y++) {
        if (y >= 20) break;
        sb[y * 32 + ((peak_x - w) & 31)] = (u16)(T_MTN_L | pal);
        for (int k = -w + 1; k < w; k++) {
            sb[y * 32 + ((peak_x + k) & 31)] = (u16)(T_MTN_FILL | pal);
        }
        sb[y * 32 + ((peak_x + w) & 31)] = (u16)(T_MTN_R | pal);
        w++;
    }
}

static void build_parallax_bgs(int lvl_idx) {
    volatile u16 *far = SCREENBLOCK(SBB_BG3_FAR);
    volatile u16 *mid = SCREENBLOCK(SBB_BG2_MID);
    u16 pal_far = (u16)(5 << 12);
    u16 pal_mid = (u16)(4 << 12);

    for (int i = 0; i < 32 * 32; i++) {
        far[i] = 0;
        mid[i] = 0;
    }

    /* ---- BG3: Distant Mountains + Sky Props ---- */
    if (LEVELS[lvl_idx].is_night) {
        /* 16x16 Glowing Crescent Moon */
        int mx = 23, my = 2;
        far[my * 32 + mx]             = (u16)(T_MOON_TL | pal_far);
        far[my * 32 + (mx + 1)]       = (u16)(T_MOON_TR | pal_far);
        far[(my + 1) * 32 + mx]       = (u16)(T_MOON_BL | pal_far);
        far[(my + 1) * 32 + (mx + 1)] = (u16)(T_MOON_BR | pal_far);

        /* Multi-size twinkling starfield */
        static const u8 big_stars[][2] = {
            {2,2},{9,4},{15,2},{29,5},{6,8},{19,6},{27,9},{12,9}
        };
        static const u8 sm_stars[][2] = {
            {4,4},{7,2},{12,3},{17,4},{21,1},{28,2},{3,6},{11,7},
            {16,8},{22,7},{30,8},{1,10},{8,11},{14,10},{25,11}
        };
        for (int i = 0; i < (int)(sizeof(big_stars) / sizeof(big_stars[0])); i++) {
            far[big_stars[i][1] * 32 + big_stars[i][0]] = (u16)(T_STAR_BG | pal_far);
        }
        for (int i = 0; i < (int)(sizeof(sm_stars) / sizeof(sm_stars[0])); i++) {
            far[sm_stars[i][1] * 32 + sm_stars[i][0]] = (u16)(T_STAR_SM | pal_far);
        }
    } else {
        /* Volumetric 2-row drifting clouds */
        place_cloud(far, 2,  3, pal_far);
        place_cloud(far, 11, 5, pal_far);
        place_cloud(far, 19, 3, pal_far);
        place_cloud(far, 26, 6, pal_far);
    }

    /* Distant mountain range along rows 11..16 */
    place_mountain(far, 4,  11, 16, pal_far);
    place_mountain(far, 13, 12, 16, pal_far);
    place_mountain(far, 21, 10, 16, pal_far);
    place_mountain(far, 29, 12, 16, pal_far);

    /* ---- BG2: Midground Hills + Trees OR Castle Silhouette ---- */
    if (LEVELS[lvl_idx].is_night) {
        /* Distant castle battlements & lit windows */
        for (int x = 0; x < 32; x++) {
            int tower = ((x & 7) == 1 || (x & 7) == 2 || (x & 7) == 3);
            if (tower) {
                mid[12 * 32 + x] = (u16)(T_CASTLE_WALL | pal_mid);
                mid[13 * 32 + x] = (u16)(((x & 7) == 2 ? T_CASTLE_WIN : T_CASTLE_WALL) | pal_mid);
                mid[14 * 32 + x] = (u16)(T_CASTLE_WALL | pal_mid);
            } else {
                mid[14 * 32 + x] = (u16)(T_CASTLE_WALL | pal_mid);
            }
            mid[15 * 32 + x] = (u16)(((x & 7) == 6 ? T_CASTLE_WIN : T_CASTLE_WALL) | pal_mid);
            mid[16 * 32 + x] = (u16)(T_CASTLE_WALL | pal_mid);
        }
    } else {
        /* Rolling shaded hills + tree silhouettes */
        for (int hx = 1; hx < 32; hx += 10) {
            mid[13 * 32 + ((hx + 2) & 31)] = (u16)(T_HILL_TOP | pal_mid);
            mid[14 * 32 + ((hx + 1) & 31)] = (u16)(T_HILL_L | pal_mid);
            mid[14 * 32 + ((hx + 2) & 31)] = (u16)(T_HILL_FILL | pal_mid);
            mid[14 * 32 + ((hx + 3) & 31)] = (u16)(T_HILL_R | pal_mid);
            mid[15 * 32 + (hx & 31)]       = (u16)(T_HILL_L | pal_mid);
            mid[15 * 32 + ((hx + 1) & 31)] = (u16)(T_HILL_FILL | pal_mid);
            mid[15 * 32 + ((hx + 2) & 31)] = (u16)(T_HILL_FILL | pal_mid);
            mid[15 * 32 + ((hx + 3) & 31)] = (u16)(T_HILL_FILL | pal_mid);
            mid[15 * 32 + ((hx + 4) & 31)] = (u16)(T_HILL_R | pal_mid);
            mid[16 * 32 + ((hx - 1) & 31)] = (u16)(T_HILL_L | pal_mid);
            for (int k = 0; k < 5; k++) {
                mid[16 * 32 + ((hx + k) & 31)] = (u16)(T_HILL_FILL | pal_mid);
            }
            mid[16 * 32 + ((hx + 5) & 31)] = (u16)(T_HILL_R | pal_mid);

            /* Companion distant tree in valley */
            int tx = (hx + 7) & 31;
            mid[14 * 32 + tx] = (u16)(T_TREE_BG_TOP | pal_mid);
            mid[15 * 32 + tx] = (u16)(T_TREE_BG_TRK | pal_mid);
            mid[16 * 32 + tx] = (u16)(T_TREE_BG_TRK | pal_mid);
        }
    }
}

/* Write one map column (MAP_H tiles) into the 64x32 sliding screenblock (SBB 29/30) */
static void upload_map_column(int col) {
    if (col < 0 || col >= MAP_W) return;
    int sbb_col = col & 63;
    volatile u16 *sb = (sbb_col < 32) ? SCREENBLOCK(SBB_BG1_MAP) : SCREENBLOCK(SBB_BG1_MAP + 1);
    int local_x = sbb_col & 31;
    for (int y = 0; y < MAP_H; y++) {
        u8 tid = g_map[y][col];
        sb[y * 32 + local_x] = tid ? (u16)(tid | ((u16)tile_palbank(tid) << 12)) : 0;
    }
}

static void sync_camera_columns(void) {
    int left_col = g_cam_x >> 3;
    int right_col = left_col + 31;
    if (left_col < 0) left_col = 0;
    if (right_col >= MAP_W) right_col = MAP_W - 1;

    if (g_loaded_col_l < 0) {
        for (int c = left_col; c <= right_col; c++) upload_map_column(c);
    } else {
        while (g_loaded_col_r < right_col) {
            g_loaded_col_r++;
            upload_map_column(g_loaded_col_r);
        }
        while (g_loaded_col_l > left_col) {
            g_loaded_col_l--;
            upload_map_column(g_loaded_col_l);
        }
    }
    g_loaded_col_l = left_col;
    g_loaded_col_r = right_col;
}

/* ======================== PARTICLE FX ======================== */
static void clear_particles(void) {
    for (int i = 0; i < MAX_PARTICLES; i++) g_particles[i].active = 0;
}

static void spawn_particles(s32 x, s32 y, u8 type, int count) {
    for (int c = 0; c < count; c++) {
        for (int i = 0; i < MAX_PARTICLES; i++) {
            Particle *p = &g_particles[i];
            if (p->active) continue;
            u32 r1 = rng_next();
            u32 r2 = rng_next();
            p->active = 1;
            p->type = type;
            p->x = x;
            p->y = y;
            if (type == PT_DUST) {
                p->vx = ((s32)(r1 & 255) - 128);
                p->vy = -60 - (s32)(r2 & 127);
                p->life = 14 + (u8)(r1 & 7);
            } else if (type == PT_SPARK) {
                p->vx = ((s32)(r1 & 511) - 256);
                p->vy = -180 - (s32)(r2 & 127);
                p->life = 16 + (u8)(r2 & 7);
            } else {
                p->vx = ((s32)(r1 & 511) - 256) + ((r1 & 1) ? 80 : -80);
                p->vy = -220 - (s32)(r2 & 191);
                p->life = 20 + (u8)(r1 & 7);
            }
            break;
        }
    }
}

static void update_particles(void) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g_particles[i];
        if (!p->active) continue;
        p->x += p->vx;
        p->y += p->vy;
        if (p->type == PT_DUST) {
            p->vy += 8;
        } else {
            p->vy += 18;
        }
        if (p->life > 0) p->life--;
        if (p->life == 0) p->active = 0;
    }
}

/* ======================== OAM HELPERS ======================== */
static void oam_clear(void) {
    for (int i = 0; i < 128; i++) {
        OAM_MEM[i].attr0 = ATTR0_HIDE;
        OAM_MEM[i].attr1 = 0;
        OAM_MEM[i].attr2 = 0;
    }
}

static void oam_set16(int idx, int x, int y, int tile, int palbank, int hflip, int prio) {
    if (idx < 0 || idx >= 128) return;
    if (x < -16 || x >= SCREEN_W + 16 || y < -16 || y >= SCREEN_H + 16) {
        OAM_MEM[idx].attr0 = ATTR0_HIDE;
        return;
    }
    OAM_MEM[idx].attr0 = (u16)(ATTR0_Y(y) | ATTR0_4BPP | ATTR0_SQUARE);
    OAM_MEM[idx].attr1 = (u16)(ATTR1_X(x) | ATTR1_SIZE_16 | (hflip ? ATTR1_HFLIP : 0));
    OAM_MEM[idx].attr2 = (u16)(ATTR2_ID(tile) | ATTR2_PALBANK(palbank) | ATTR2_PRIO(prio));
}

static void oam_set16x8(int idx, int x, int y, int tile, int palbank, int blend, int prio) {
    if (idx < 0 || idx >= 128) return;
    if (x < -16 || x >= SCREEN_W + 16 || y < -8 || y >= SCREEN_H + 8) {
        OAM_MEM[idx].attr0 = ATTR0_HIDE;
        return;
    }
    OAM_MEM[idx].attr0 = (u16)(ATTR0_Y(y) | ATTR0_4BPP | ATTR0_WIDE | (blend ? ATTR0_BLEND : 0));
    OAM_MEM[idx].attr1 = (u16)(ATTR1_X(x) | ATTR1_SIZE_16x8);
    OAM_MEM[idx].attr2 = (u16)(ATTR2_ID(tile) | ATTR2_PALBANK(palbank) | ATTR2_PRIO(prio));
}

static void oam_set8(int idx, int x, int y, int tile, int palbank, int blend, int prio) {
    if (idx < 0 || idx >= 128) return;
    if (x < -8 || x >= SCREEN_W + 8 || y < -8 || y >= SCREEN_H + 8) {
        OAM_MEM[idx].attr0 = ATTR0_HIDE;
        return;
    }
    OAM_MEM[idx].attr0 = (u16)(ATTR0_Y(y) | ATTR0_4BPP | ATTR0_SQUARE | (blend ? ATTR0_BLEND : 0));
    OAM_MEM[idx].attr1 = (u16)(ATTR1_X(x) | ATTR1_SIZE_8x8);
    OAM_MEM[idx].attr2 = (u16)(ATTR2_ID(tile) | ATTR2_PALBANK(palbank) | ATTR2_PRIO(prio));
}

/* ======================== LEVEL INIT ======================== */
static void start_level(int lvl_idx, int keep_power) {
    g_level = lvl_idx;
    apply_level_palette(lvl_idx);
    build_parallax_bgs(lvl_idx);
    build_level_map(lvl_idx, g_map);

    g_cam_x = 0;
    g_loaded_col_l = -1;
    g_loaded_col_r = -1;
    sync_camera_columns();

    u8 prev_power = keep_power ? g_player.power : 0;
    u8 prev_hp    = keep_power ? g_player.hp    : 3;

    g_player.x = 24 * FP_ONE;
    g_player.y = 14 * 8 * FP_ONE;
    g_player.vx = 0;
    g_player.vy = 0;
    g_player.facing = 1;
    g_player.on_ground = 0;
    g_player.coyote = 0;
    g_player.jump_buf = 0;
    g_player.power = prev_power;
    g_player.hp = prev_hp;
    g_player.invuln = 0;
    g_player.shoot_cd = 0;
    g_player.anim = 0;

    const LevelDef *lv = &LEVELS[lvl_idx];
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (i < lv->enemy_count) {
            const EnemySpawn *es = &lv->enemies[i];
            g_enemies[i].active = 1;
            g_enemies[i].alive  = 1;
            g_enemies[i].type   = es->type;
            g_enemies[i].x      = es->tx * 8 * FP_ONE;
            g_enemies[i].y      = es->ty * 8 * FP_ONE;
            g_enemies[i].base_y = g_enemies[i].y;
            g_enemies[i].min_x  = (es->tx - es->range_tiles) * 8 * FP_ONE;
            g_enemies[i].max_x  = (es->tx + es->range_tiles) * 8 * FP_ONE;
            g_enemies[i].vx     = (es->type == ENEMY_BEETLE) ? 185 : (es->type == ENEMY_BIRD ? 150 : 105);
            g_enemies[i].phase  = (u8)(i * 23);
        } else {
            g_enemies[i].active = 0;
            g_enemies[i].alive  = 0;
        }
    }

    for (int i = 0; i < MAX_ITEMS; i++) {
        if (i < lv->item_count) {
            const ItemSpawn *is = &lv->items[i];
            int hidden_in_block = (is->type == ITEM_GREEN_APPLE || is->type == ITEM_RED_APPLE);
            g_items[i].active     = hidden_in_block ? 0 : 1;
            g_items[i].type       = is->type;
            g_items[i].x          = is->tx * 8 * FP_ONE;
            g_items[i].y          = is->ty * 8 * FP_ONE;
            g_items[i].vy         = 0;
            g_items[i].from_block = hidden_in_block ? 1 : 0;
        } else {
            g_items[i].active = 0;
            g_items[i].from_block = 0;
        }
    }

    for (int i = 0; i < 2; i++) g_fireballs[i].active = 0;
    clear_particles();

    hud_clear();
    update_hud();
    REG_BG1HOFS = 0;
    REG_BG2HOFS = 0;
    REG_BG3HOFS = 0;
}

/* Reveal an apple item placed right above a ? block */
static void bump_qblock(int bx, int by) {
    g_map[by][bx] = T_QUSED;
    upload_map_column(bx);
    sfx_power();
    spawn_particles((bx * 8 + 4) * FP_ONE, (by * 8) * FP_ONE, PT_SPARK, 5);

    for (int i = 0; i < MAX_ITEMS; i++) {
        if (g_items[i].from_block && !g_items[i].active) {
            int ix = (g_items[i].x >> FP_SHIFT) >> 3;
            int iy = (g_items[i].y >> FP_SHIFT) >> 3;
            if (ix >= bx - 1 && ix <= bx + 1 && iy >= by - 3 && iy <= by) {
                g_items[i].active = 1;
                g_items[i].from_block = 0;
                g_items[i].y = (by * 8 - 16) * FP_ONE;
                g_items[i].vy = -260;
                return;
            }
        }
    }
}

/* Small integer sine approximation (-3..+3 px bob) */
static s32 bird_bob(u8 phase) {
    static const s8 LUT[16] = {0, 1, 2, 3, 3, 3, 2, 1, 0, -1, -2, -3, -3, -3, -2, -1};
    return (s32)LUT[(phase >> 4) & 15] * FP_ONE;
}

static void damage_player(void) {
    if (g_player.invuln > 0) return;
    sfx_hurt();
    spawn_particles(g_player.x + 6 * FP_ONE, g_player.y + 6 * FP_ONE, PT_STAR, 5);
    if (g_player.power > 0) {
        g_player.power--;
        g_player.invuln = 75;
        g_player.vy = -450;
    } else {
        if (g_player.hp > 0) g_player.hp--;
        if (g_player.hp == 0) {
            g_state = STATE_GAMEOVER;
            g_state_timer = 0;
            hud_clear();
            hud_print(9, 8,  "GAME OVER", 8);
            hud_print(6, 11, "PRESS START OR A", 6);
            return;
        }
        g_player.invuln = 90;
        g_player.vy = -480;
    }
    update_hud();
}

static void spawn_fireball(void) {
    for (int i = 0; i < 2; i++) {
        if (!g_fireballs[i].active) {
            g_fireballs[i].active = 1;
            g_fireballs[i].x = g_player.x + (g_player.facing > 0 ? 12 * FP_ONE : -4 * FP_ONE);
            g_fireballs[i].y = g_player.y + 4 * FP_ONE;
            g_fireballs[i].vx = g_player.facing * 720;
            g_fireballs[i].vy = -60;
            g_fireballs[i].life = 70;
            sfx_fire();
            spawn_particles(g_fireballs[i].x, g_fireballs[i].y, PT_SPARK, 3);
            g_player.shoot_cd = 16;
            return;
        }
    }
}

/* ======================== TILE COLLISION ======================== */
static int tile_solid_at(int px, int py) {
    int tx = px >> 3;
    int ty = py >> 3;
    if (tx < 0 || tx >= MAP_W) return 1;
    if (ty < 0) return 0;
    if (ty >= MAP_H) return 0;
    return is_solid_tile(g_map[ty][tx]);
}

/* Find ground surface Y directly under (cx, start_y), up to 48px down */
static int find_shadow_y(int cx, int start_y) {
    for (int dy = 0; dy <= 48; dy += 4) {
        int cy = start_y + dy;
        if (tile_solid_at(cx, cy)) {
            return cy & ~7;
        }
    }
    return -1;
}

/* ======================== UPDATE GAMEPLAY ======================== */
static void update_playing(void) {
    int max_spd = (g_player.power > 0) ? MAX_SPD_PWR : MAX_SPD_NORM;
    int jump_v  = (g_player.power > 0) ? JUMP_PWR : JUMP_NORM;
    u8 was_on_ground = g_player.on_ground;

    /* Horizontal movement */
    if (key_down(KEY_RIGHT)) {
        g_player.vx += ACCEL;
        if (g_player.vx > max_spd) g_player.vx = max_spd;
        g_player.facing = 1;
    } else if (key_down(KEY_LEFT)) {
        g_player.vx -= ACCEL;
        if (g_player.vx < -max_spd) g_player.vx = -max_spd;
        g_player.facing = -1;
    } else {
        if (g_player.vx > FRICTION) g_player.vx -= FRICTION;
        else if (g_player.vx < -FRICTION) g_player.vx += FRICTION;
        else g_player.vx = 0;
    }

    /* Jump buffer + coyote time */
    if (key_pressed(KEY_A) || key_pressed(KEY_UP)) g_player.jump_buf = 6;
    else if (g_player.jump_buf > 0) g_player.jump_buf--;

    if (g_player.on_ground) g_player.coyote = 6;
    else if (g_player.coyote > 0) g_player.coyote--;

    if (g_player.jump_buf > 0 && g_player.coyote > 0) {
        g_player.vy = jump_v;
        g_player.on_ground = 0;
        g_player.coyote = 0;
        g_player.jump_buf = 0;
        sfx_jump();
        spawn_particles(g_player.x + 6 * FP_ONE, g_player.y + 13 * FP_ONE, PT_DUST, 3);
    }

    /* Variable jump cut on button release */
    if (!key_down(KEY_A) && !key_down(KEY_UP) && g_player.vy < -280) {
        g_player.vy = -280;
    }

    /* Red Apple power: shoot energy fireball with B */
    if (g_player.shoot_cd > 0) g_player.shoot_cd--;
    if (g_player.power == 2 && key_pressed(KEY_B) && g_player.shoot_cd == 0) {
        spawn_fireball();
    }

    if (g_player.invuln > 0) g_player.invuln--;

    /* Apply horizontal velocity with wall collision */
    g_player.x += g_player.vx;
    int px = g_player.x >> FP_SHIFT;
    int py = g_player.y >> FP_SHIFT;
    if (px < 0) { px = 0; g_player.x = 0; g_player.vx = 0; }
    if (g_player.vx > 0) {
        if (tile_solid_at(px + 13, py + 2) || tile_solid_at(px + 13, py + 13)) {
            px = ((px + 13) & ~7) - 14;
            g_player.x = px * FP_ONE;
            g_player.vx = 0;
        }
    } else if (g_player.vx < 0) {
        if (tile_solid_at(px + 2, py + 2) || tile_solid_at(px + 2, py + 13)) {
            px = ((px + 2) & ~7) + 6;
            g_player.x = px * FP_ONE;
            g_player.vx = 0;
        }
    }

    /* Apply gravity & vertical collision */
    g_player.vy += GRAVITY;
    if (g_player.vy > MAX_FALL) g_player.vy = MAX_FALL;
    g_player.y += g_player.vy;
    py = g_player.y >> FP_SHIFT;
    g_player.on_ground = 0;

    if (g_player.vy >= 0) {
        if (tile_solid_at(px + 3, py + 16) || tile_solid_at(px + 12, py + 16)) {
            int fall_vy = g_player.vy;
            py = ((py + 16) & ~7) - 16;
            g_player.y = py * FP_ONE;
            g_player.vy = 0;
            g_player.on_ground = 1;
            if (!was_on_ground && fall_vy > 180) {
                spawn_particles(g_player.x + 6 * FP_ONE, g_player.y + 14 * FP_ONE, PT_DUST, 3);
            }
        }
    } else {
        int hit_l = tile_solid_at(px + 3, py + 1);
        int hit_r = tile_solid_at(px + 12, py + 1);
        if (hit_l || hit_r) {
            int check_tx = hit_l ? ((px + 3) >> 3) : ((px + 12) >> 3);
            int check_ty = (py + 1) >> 3;
            if (check_tx >= 0 && check_tx < MAP_W && check_ty >= 0 && check_ty < MAP_H) {
                if (g_map[check_ty][check_tx] == T_QBLOCK) {
                    bump_qblock(check_tx, check_ty);
                }
            }
            py = ((py + 1) & ~7) + 7;
            g_player.y = py * FP_ONE;
            g_player.vy = 0;
        }
    }

    /* Pit fall check */
    if (py > SCREEN_H + 8) {
        sfx_hurt();
        if (g_player.hp > 1) {
            g_player.hp--;
            start_level(g_level, 1);
            return;
        } else {
            g_player.hp = 0;
            g_state = STATE_GAMEOVER;
            g_state_timer = 0;
            hud_clear();
            hud_print(9, 8,  "GAME OVER", 8);
            hud_print(6, 11, "PRESS START OR A", 6);
            return;
        }
    }

    /* Walk animation */
    if (g_player.vx != 0 && g_player.on_ground) {
        g_player.anim++;
    } else {
        g_player.anim = 0;
    }

    /* Check finish flagpole */
    if (((px + 12) >> 3) >= FLAG_TILE_X) {
        sfx_clear();
        g_score += 500;
        g_state_timer = 0;
        spawn_particles(g_player.x + 8 * FP_ONE, g_player.y, PT_STAR, 6);
        if (g_level < 2) {
            g_state = STATE_STAGE_CLEAR;
            hud_clear();
            hud_print(8, 8, "STAGE CLEAR!", 7);
            hud_print(7, 11, "PRESS START OR A", 6);
        } else {
            g_state = STATE_VICTORY;
            hud_clear();
            hud_print(8, 7, "YOU WIN! *", 9);
            hud_print(6, 9, "LOSENTO HERO!", 7);
            hud_print(8, 12, "SCORE:", 6);
            hud_print_num(15, 12, g_score, 5, 9);
            hud_print(5, 15, "PRESS START TO REPLAY", 6);
        }
        return;
    }

    /* Update camera */
    int target_cam = px - 92;
    if (target_cam < 0) target_cam = 0;
    if (target_cam > MAP_W * 8 - SCREEN_W) target_cam = MAP_W * 8 - SCREEN_W;
    g_cam_x = target_cam;
    sync_camera_columns();

    /* Update items */
    for (int i = 0; i < MAX_ITEMS; i++) {
        Item *it = &g_items[i];
        if (!it->active) continue;
        if (it->vy != 0) {
            it->y += it->vy;
            it->vy += 20;
            if (it->vy > 180) it->vy = 0;
        }
        int ix = it->x >> FP_SHIFT;
        int iy = it->y >> FP_SHIFT;
        if (px + 13 > ix + 2 && px + 2 < ix + 14 && py + 15 > iy + 2 && py + 2 < iy + 14) {
            it->active = 0;
            spawn_particles(it->x + 6 * FP_ONE, it->y + 6 * FP_ONE, PT_SPARK, 5);
            if (it->type == ITEM_STAR) {
                g_score += 50;
                sfx_star();
            } else if (it->type == ITEM_GREEN_APPLE) {
                if (g_player.power < 1) g_player.power = 1;
                g_score += 200;
                sfx_power();
            } else if (it->type == ITEM_RED_APPLE) {
                g_player.power = 2;
                g_score += 300;
                sfx_power();
            }
            update_hud();
        }
    }

    /* Update fireballs */
    for (int i = 0; i < 2; i++) {
        Fireball *fb = &g_fireballs[i];
        if (!fb->active) continue;
        fb->x += fb->vx;
        fb->y += fb->vy;
        fb->vy += 22;
        if (fb->life > 0) fb->life--;
        if ((g_frame & 3) == 0) {
            spawn_particles(fb->x + 4 * FP_ONE, fb->y + 4 * FP_ONE, PT_SPARK, 1);
        }
        int fx = fb->x >> FP_SHIFT;
        int fy = fb->y >> FP_SHIFT;
        if (fb->life == 0 || fx < g_cam_x - 16 || fx > g_cam_x + SCREEN_W + 16 || fy > SCREEN_H) {
            fb->active = 0;
            continue;
        }
        if (tile_solid_at(fx + 6, fy + 10)) {
            fb->vy = -260;
        }
        if (tile_solid_at(fx + (fb->vx > 0 ? 11 : 4), fy + 6)) {
            spawn_particles(fb->x + 4 * FP_ONE, fb->y + 4 * FP_ONE, PT_SPARK, 3);
            fb->active = 0;
            continue;
        }
        /* Hit enemies */
        for (int e = 0; e < MAX_ENEMIES; e++) {
            Enemy *en = &g_enemies[e];
            if (!en->alive) continue;
            int ex = en->x >> FP_SHIFT;
            int ey = en->y >> FP_SHIFT;
            if (fx + 12 > ex + 2 && fx + 2 < ex + 14 && fy + 12 > ey + 2 && fy + 2 < ey + 14) {
                en->alive = 0;
                fb->active = 0;
                g_score += 150;
                sfx_stomp();
                spawn_particles(en->x + 6 * FP_ONE, en->y + 6 * FP_ONE, PT_STAR, 6);
                update_hud();
                break;
            }
        }
    }

    /* Update enemies */
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *en = &g_enemies[i];
        if (!en->alive) continue;
        en->phase += 4;
        en->x += en->vx;
        if (en->x <= en->min_x) { en->x = en->min_x; en->vx = (en->vx < 0) ? -en->vx : en->vx; }
        if (en->x >= en->max_x) { en->x = en->max_x; en->vx = (en->vx > 0) ? -en->vx : en->vx; }
        if (en->type == ENEMY_BIRD) {
            en->y = en->base_y + bird_bob(en->phase);
        }

        int ex = en->x >> FP_SHIFT;
        int ey = en->y >> FP_SHIFT;
        if (px + 13 > ex + 2 && px + 2 < ex + 14 && py + 15 > ey + 3 && py + 2 < ey + 14) {
            if (g_player.vy > 0 && py + 10 < ey + 10) {
                en->alive = 0;
                g_player.vy = -520;
                g_score += 100;
                sfx_stomp();
                spawn_particles(en->x + 6 * FP_ONE, en->y + 6 * FP_ONE, PT_STAR, 6);
                update_hud();
            } else {
                damage_player();
            }
        }
    }

    update_particles();
}

/* ======================== RENDER ======================== */
static void render_scene(void) {
    /* 4-layer parallax scroll speeds */
    REG_BG1HOFS = (u16)(g_cam_x & 511);
    REG_BG2HOFS = (u16)((g_cam_x >> 1) & 255);
    REG_BG3HOFS = (u16)(((g_cam_x >> 2) + (LEVELS[g_level].is_night ? 0 : (g_frame >> 4))) & 255);

    int oam_idx = 0;

    if (g_state == STATE_TITLE) {
        int bob = ((g_frame >> 3) & 1) ? -1 : 0;
        int p_tile = ((g_frame >> 5) & 1) ? SP_LOSENTO_IDLE_2 : SP_LOSENTO_IDLE_1;
        int b_tile = ((g_frame >> 3) & 1) ? SP_BIRD_1 : SP_BIRD_2;
        int s_tile = ((g_frame >> 4) & 1) ? SP_STAR_2 : SP_STAR_1;

        /* Soft ground drop-shadows */
        oam_set16x8(oam_idx++, 86,  132, SP_SHADOW, PAL_FX, 1, 1);
        oam_set16x8(oam_idx++, 114, 132, SP_SHADOW, PAL_FX, 1, 1);
        oam_set16x8(oam_idx++, 134, 132, SP_SHADOW, PAL_FX, 1, 1);

        oam_set16(oam_idx++, 86,  120,       p_tile,          PAL_LOSENTO_NORM, 0, 1);
        oam_set16(oam_idx++, 114, 118 + bob, SP_APPLE_GREEN,  PAL_GREEN_APPLE,  0, 1);
        oam_set16(oam_idx++, 134, 118 - bob, SP_APPLE_RED,    PAL_RED_APPLE,    0, 1);
        oam_set16(oam_idx++, 162, 100 + (bird_bob((u8)(g_frame * 2)) >> FP_SHIFT), b_tile, PAL_BIRD, 1, 1);
        oam_set16(oam_idx++, 62,  104 - (bird_bob((u8)(g_frame * 2)) >> FP_SHIFT), s_tile, PAL_STAR, 0, 1);

        for (int i = oam_idx; i < 128; i++) OAM_MEM[i].attr0 = ATTR0_HIDE;
        return;
    }

    /* Render Particle FX (translucent glow/dust, 8x8) */
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g_particles[i];
        if (!p->active) continue;
        int sx = (p->x >> FP_SHIFT) - g_cam_x;
        int sy = (p->y >> FP_SHIFT);
        int tile = (p->type == PT_DUST)  ? SP_PART_DUST :
                   (p->type == PT_SPARK) ? SP_PART_SPARK : SP_PART_STAR;
        oam_set8(oam_idx++, sx, sy, tile, PAL_FX, 1, 0);
    }

    /* Render Items with gentle bobbing & twinkling stars */
    for (int i = 0; i < MAX_ITEMS; i++) {
        Item *it = &g_items[i];
        if (!it->active) continue;
        int sx = (it->x >> FP_SHIFT) - g_cam_x;
        int bob = (int)(bird_bob((u8)(g_frame * 3 + i * 29)) >> (FP_SHIFT + 1));
        int sy = (it->y >> FP_SHIFT) + bob;
        int tile = (it->type == ITEM_GREEN_APPLE) ? SP_APPLE_GREEN :
                   (it->type == ITEM_RED_APPLE)   ? SP_APPLE_RED :
                   (((g_frame >> 4) & 1) ? SP_STAR_2 : SP_STAR_1);
        int pal  = (it->type == ITEM_GREEN_APPLE) ? PAL_GREEN_APPLE :
                   (it->type == ITEM_RED_APPLE)   ? PAL_RED_APPLE : PAL_STAR;
        oam_set16(oam_idx++, sx, sy, tile, pal, 0, 1);
    }

    /* Render Enemies */
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Enemy *en = &g_enemies[i];
        if (!en->alive) continue;
        int sx = (en->x >> FP_SHIFT) - g_cam_x;
        int sy = (en->y >> FP_SHIFT);
        int f2 = (g_frame >> 3) & 1;
        int tile = (en->type == ENEMY_LADYBUG) ? (f2 ? SP_LADYBUG_2 : SP_LADYBUG_1) :
                   (en->type == ENEMY_BEETLE)  ? (f2 ? SP_BEETLE_2  : SP_BEETLE_1)  :
                                                 (f2 ? SP_BIRD_2    : SP_BIRD_1);
        int pal  = (en->type == ENEMY_LADYBUG) ? PAL_LADYBUG :
                   (en->type == ENEMY_BEETLE)  ? PAL_BEETLE  : PAL_BIRD;
        int flip = (en->vx > 0) ? 1 : 0;
        oam_set16(oam_idx++, sx, sy, tile, pal, flip, 1);
    }

    /* Render Fireballs (2-frame plasma animation) */
    for (int i = 0; i < 2; i++) {
        Fireball *fb = &g_fireballs[i];
        if (!fb->active) continue;
        int sx = (fb->x >> FP_SHIFT) - g_cam_x;
        int sy = (fb->y >> FP_SHIFT);
        int f_tile = ((g_frame >> 2) & 1) ? SP_FIREBALL_2 : SP_FIREBALL_1;
        oam_set16(oam_idx++, sx, sy, f_tile, PAL_RED_APPLE, (g_frame >> 3) & 1, 0);
    }

    /* Grounded translucent drop-shadow under Losento */
    {
        int px = g_player.x >> FP_SHIFT;
        int py = g_player.y >> FP_SHIFT;
        int sh_y = find_shadow_y(px + 8, py + 16);
        if (sh_y >= 0) {
            oam_set16x8(oam_idx++, px - g_cam_x, sh_y - 4, SP_SHADOW, PAL_FX, 1, 1);
        }
    }

    /* Render Losento (4-step walk, breathing idle, distinct jump/fall) */
    if ((g_player.invuln & 4) == 0) {
        int sx = (g_player.x >> FP_SHIFT) - g_cam_x;
        int sy = (g_player.y >> FP_SHIFT);
        int p_tile;
        if (!g_player.on_ground) {
            p_tile = (g_player.vy < 0) ? SP_LOSENTO_JUMP : SP_LOSENTO_FALL;
        } else if (g_player.vx != 0) {
            static const u8 WALK_SEQ[4] = {
                SP_LOSENTO_WALK_1, SP_LOSENTO_WALK_2, SP_LOSENTO_WALK_3, SP_LOSENTO_WALK_2
            };
            p_tile = WALK_SEQ[(g_player.anim >> 2) & 3];
        } else {
            p_tile = ((g_frame >> 5) & 1) ? SP_LOSENTO_IDLE_2 : SP_LOSENTO_IDLE_1;
        }
        int p_pal = (g_player.power == 2) ? PAL_LOSENTO_RED :
                    (g_player.power == 1) ? PAL_LOSENTO_GREEN : PAL_LOSENTO_NORM;
        oam_set16(oam_idx++, sx, sy, p_tile, p_pal, g_player.facing < 0, 1);
    }

    for (int i = oam_idx; i < 128; i++) OAM_MEM[i].attr0 = ATTR0_HIDE;
}

static void show_title(void) {
    g_state = STATE_TITLE;
    g_state_timer = 0;
    start_level(0, 0);
    hud_clear();
    hud_print(11, 3, "LOSENTO", 9);
    hud_print(7,  5, "ATARI RETRO HUB", 6);
    hud_print(6, 15, "PRESS START OR A", 7);
}

/* ======================== MAIN ======================== */
int main(void) {
    /* Mode 0: BG0 (HUD), BG1 (level), BG2 (mid hills/castle), BG3 (far clouds/mtns/moon), OBJ (1D) */
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_BG2 | DCNT_BG3 | DCNT_OBJ | DCNT_OBJ_1D;
    REG_BG0CNT  = BG_PRIO(0) | BG_CBB(0) | BG_SBB(SBB_BG0_HUD) | BG_4BPP | BG_SIZE_32x32;
    REG_BG1CNT  = BG_PRIO(1) | BG_CBB(0) | BG_SBB(SBB_BG1_MAP) | BG_4BPP | BG_SIZE_64x32;
    REG_BG2CNT  = BG_PRIO(2) | BG_CBB(0) | BG_SBB(SBB_BG2_MID) | BG_4BPP | BG_SIZE_32x32;
    REG_BG3CNT  = BG_PRIO(3) | BG_CBB(0) | BG_SBB(SBB_BG3_FAR) | BG_4BPP | BG_SIZE_32x32;

    /* Hardware Alpha Blending: atmospheric far BG3 + translucent shadow/FX sprites */
    REG_BLDCNT   = BLDCNT_SRC_BG3 | BLDCNT_MODE_ALPHA |
                   BLDCNT_DST_BG1 | BLDCNT_DST_BG2 | BLDCNT_DST_BG3 | BLDCNT_DST_BD;
    REG_BLDALPHA = BLDALPHA(12, 5);

    REG_BG0HOFS = 0; REG_BG0VOFS = 0;
    REG_BG1HOFS = 0; REG_BG1VOFS = 0;
    REG_BG2HOFS = 0; REG_BG2VOFS = 0;
    REG_BG3HOFS = 0; REG_BG3VOFS = 0;

    load_all_graphics();
    sound_init();
    oam_clear();
    show_title();

    while (1) {
        wait_vblank();

        /* Stop HDMA safely during VBlank and seed scanline 0 sky color */
        REG_DMA0CNT_H = 0;
        BG_PALETTE[0] = g_sky_lut[0];

        g_frame++;
        g_keys_prev = g_keys_now;
        g_keys_now = (u16)(~REG_KEYINPUT);

        /* Animate ? blocks, flag pennant, torches & twinkling stars in VRAM */
        animate_bg_tiles(g_frame);

        if (g_state == STATE_TITLE) {
            if (((g_frame >> 5) & 1) == 0) {
                hud_print(6, 15, "PRESS START OR A", 7);
            } else {
                hud_print(6, 15, "                ", 6);
            }
            if (key_pressed(KEY_START) || key_pressed(KEY_A)) {
                g_score = 0;
                g_state = STATE_PLAYING;
                start_level(0, 0);
                sfx_power();
            }
        } else if (g_state == STATE_PLAYING) {
            update_playing();
        } else if (g_state == STATE_STAGE_CLEAR) {
            g_state_timer++;
            update_particles();
            if (g_state_timer > 20 && (key_pressed(KEY_START) || key_pressed(KEY_A))) {
                g_state = STATE_PLAYING;
                start_level(g_level + 1, 1);
            }
        } else if (g_state == STATE_VICTORY || g_state == STATE_GAMEOVER) {
            g_state_timer++;
            update_particles();
            if (g_state_timer > 25 && (key_pressed(KEY_START) || key_pressed(KEY_A))) {
                g_score = 0;
                g_state = STATE_PLAYING;
                start_level(0, 0);
            }
        }

        render_scene();

        /* Re-arm DMA0 HBlank repeat for scanlines 1..159 sky gradient */
        REG_DMA0SAD   = (u32)&g_sky_lut[1];
        REG_DMA0DAD   = (u32)&BG_PALETTE[0];
        REG_DMA0CNT_L = 1;
        REG_DMA0CNT_H = DMA_HDMA_16;
    }

    return 0;
}
