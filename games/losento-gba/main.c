#include "gba_regs.h"
#include "sprites.h"
#include "levels.h"

/* Screenblock assignments */
#define SBB_BG0_SKY   28   /* 32x32 clouds / stars */
#define SBB_BG1_MAP   29   /* 64x32 sliding level map (uses SBB 29 & 30) */
#define SBB_BG2_HUD   31   /* 32x32 HUD & text banners */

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

static u8  g_map[MAP_H][MAP_W];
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

static inline int key_down(u16 k)    { return (g_keys_now & k) != 0; }
static inline int key_pressed(u16 k) { return ((g_keys_now & k) != 0) && ((g_keys_prev & k) == 0); }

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

/* ======================== PALETTES ======================== */
static void apply_level_palette(int lvl_idx) {
    const LevelDef *lv = &LEVELS[lvl_idx];
    BG_PALETTE[0]  = lv->sky;
    BG_PALETTE[1]  = RGB15(3, 2, 2);
    BG_PALETTE[2]  = lv->grass_hi;
    BG_PALETTE[3]  = lv->grass_sh;
    BG_PALETTE[4]  = lv->dirt_main;
    BG_PALETTE[5]  = lv->dirt_dark;
    BG_PALETTE[6]  = lv->dirt_hi;
    BG_PALETTE[7]  = lv->wood_main;
    BG_PALETTE[8]  = lv->wood_dark;
    BG_PALETTE[9]  = lv->wood_hi;
    BG_PALETTE[10] = RGB15(31, 24, 5);
    BG_PALETTE[11] = RGB15(21, 13, 2);
    BG_PALETTE[12] = lv->cloud_hi;
    BG_PALETTE[13] = lv->cloud_sh;
    BG_PALETTE[14] = RGB15(29, 7, 5);
    BG_PALETTE[15] = RGB15(31, 30, 25);

    /* HUD Palette 1: White */
    BG_PALETTE[16 + 0] = 0;
    BG_PALETTE[16 + 1] = RGB15(2, 2, 2);
    BG_PALETTE[16 + 2] = RGB15(31, 31, 30);

    /* HUD Palette 2: Green */
    BG_PALETTE[32 + 0] = 0;
    BG_PALETTE[32 + 1] = RGB15(2, 4, 2);
    BG_PALETTE[32 + 2] = RGB15(10, 31, 10);

    /* HUD Palette 3: Red/Amber */
    BG_PALETTE[48 + 0] = 0;
    BG_PALETTE[48 + 1] = RGB15(5, 1, 1);
    BG_PALETTE[48 + 2] = RGB15(31, 11, 7);

    /* HUD Palette 4: Gold */
    BG_PALETTE[64 + 0] = 0;
    BG_PALETTE[64 + 1] = RGB15(6, 3, 1);
    BG_PALETTE[64 + 2] = RGB15(31, 25, 6);
}

/* ======================== HUD & TEXT ======================== */
static void hud_clear(void) {
    volatile u16 *sb = SCREENBLOCK(SBB_BG2_HUD);
    for (int i = 0; i < 32 * 32; i++) sb[i] = 0;
}

static void hud_print(int tx, int ty, const char *s, int palbank) {
    volatile u16 *sb = SCREENBLOCK(SBB_BG2_HUD);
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
    /* Convert integer to decimal digits without requiring libgcc division */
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
    hud_print(1, 0, "L", 1);
    hud_print_num(2, 0, g_level + 1, 1, 4);

    if (g_player.power == 2) {
        hud_print(5, 0, "RED!", 3);
    } else if (g_player.power == 1) {
        hud_print(5, 0, "GRN ", 2);
    } else {
        hud_print(5, 0, "NORM", 1);
    }

    hud_print(11, 0, "HP:", 1);
    for (int i = 0; i < 3; i++) {
        hud_print(14 + i, 0, (i < g_player.hp) ? "@" : " ", 3);
    }

    hud_print(19, 0, "SC:", 1);
    hud_print_num(22, 0, g_score, 5, 4);
}

/* ======================== SKY / PARALLAX ======================== */
static void build_sky_bg(int lvl_idx) {
    volatile u16 *sb = SCREENBLOCK(SBB_BG0_SKY);
    for (int i = 0; i < 32 * 32; i++) sb[i] = 0;

    if (LEVELS[lvl_idx].is_night) {
        static const u8 stars[][2] = {
            {2,2},{7,4},{12,1},{18,3},{24,2},{29,5},
            {4,7},{10,8},{16,6},{22,9},{27,7},{1,11},
            {9,12},{15,10},{20,13},{26,11},{30,3},{13,5}
        };
        int n = (int)(sizeof(stars) / sizeof(stars[0]));
        for (int i = 0; i < n; i++) {
            sb[stars[i][1] * 32 + stars[i][0]] = T_STAR_BG;
        }
    } else {
        static const u8 clouds[][2] = { {2,3}, {11,5}, {20,2}, {26,6} };
        for (int i = 0; i < 4; i++) {
            int cx = clouds[i][0];
            int cy = clouds[i][1];
            sb[cy * 32 + (cx & 31)]       = T_CLOUD_L;
            sb[cy * 32 + ((cx + 1) & 31)] = T_CLOUD_M;
            sb[cy * 32 + ((cx + 2) & 31)] = T_CLOUD_M;
            sb[cy * 32 + ((cx + 3) & 31)] = T_CLOUD_R;
        }
    }

    /* Gentle distant hills along row 14..16 */
    for (int hx = 2; hx < 32; hx += 10) {
        sb[14 * 32 + ((hx + 1) & 31)] = T_HILL_L;
        sb[14 * 32 + ((hx + 2) & 31)] = T_HILL_R;
        sb[15 * 32 + (hx & 31)]       = T_HILL_L;
        sb[15 * 32 + ((hx + 1) & 31)] = T_HILL_FILL;
        sb[15 * 32 + ((hx + 2) & 31)] = T_HILL_FILL;
        sb[15 * 32 + ((hx + 3) & 31)] = T_HILL_R;
        sb[16 * 32 + ((hx - 1) & 31)] = T_HILL_L;
        for (int k = 0; k < 4; k++) sb[16 * 32 + ((hx + k) & 31)] = T_HILL_FILL;
        sb[16 * 32 + ((hx + 4) & 31)] = T_HILL_R;
    }
}

/* Write one map column (MAP_H tiles) into the 64x32 sliding screenblock (SBB 29/30) */
static void upload_map_column(int col) {
    if (col < 0 || col >= MAP_W) return;
    int sbb_col = col & 63;
    volatile u16 *sb = (sbb_col < 32) ? SCREENBLOCK(SBB_BG1_MAP) : SCREENBLOCK(SBB_BG1_MAP + 1);
    int local_x = sbb_col & 31;
    for (int y = 0; y < MAP_H; y++) {
        sb[y * 32 + local_x] = g_map[y][col];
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

/* ======================== LEVEL INIT ======================== */
static void start_level(int lvl_idx, int keep_power) {
    g_level = lvl_idx;
    apply_level_palette(lvl_idx);
    build_sky_bg(lvl_idx);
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
            /* Apples inside ? blocks stay hidden until player bumps the block; stars are visible immediately */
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

    hud_clear();
    update_hud();
    REG_BG1HOFS = 0;
    REG_BG0HOFS = 0;
}

/* Reveal an apple item placed right above a ? block */
static void bump_qblock(int bx, int by) {
    g_map[by][bx] = T_QUSED;
    upload_map_column(bx);
    sfx_power();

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

/* Small integer sine approximation (-3..+3 px bob for birds) */
static s32 bird_bob(u8 phase) {
    static const s8 LUT[16] = {0, 1, 2, 3, 3, 3, 2, 1, 0, -1, -2, -3, -3, -3, -2, -1};
    return (s32)LUT[(phase >> 4) & 15] * FP_ONE;
}

static void damage_player(void) {
    if (g_player.invuln > 0) return;
    sfx_hurt();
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
            hud_print(9, 8,  "GAME OVER", 3);
            hud_print(6, 11, "PRESS START OR A", 1);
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

/* ======================== UPDATE GAMEPLAY ======================== */
static void update_playing(void) {
    int max_spd = (g_player.power > 0) ? MAX_SPD_PWR : MAX_SPD_NORM;
    int jump_v  = (g_player.power > 0) ? JUMP_PWR : JUMP_NORM;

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
            py = ((py + 16) & ~7) - 16;
            g_player.y = py * FP_ONE;
            g_player.vy = 0;
            g_player.on_ground = 1;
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
            hud_print(9, 8,  "GAME OVER", 3);
            hud_print(6, 11, "PRESS START OR A", 1);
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
        if (g_level < 2) {
            g_state = STATE_STAGE_CLEAR;
            hud_clear();
            hud_print(8, 8, "STAGE CLEAR!", 2);
            hud_print(7, 11, "PRESS START OR A", 1);
        } else {
            g_state = STATE_VICTORY;
            hud_clear();
            hud_print(8, 7, "YOU WIN! *", 4);
            hud_print(6, 9, "LOSENTO HERO!", 2);
            hud_print(8, 12, "SCORE:", 1);
            hud_print_num(15, 12, g_score, 5, 4);
            hud_print(5, 15, "PRESS START TO REPLAY", 1);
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
            /* Stomp check */
            if (g_player.vy > 0 && py + 10 < ey + 10) {
                en->alive = 0;
                g_player.vy = -520;
                g_score += 100;
                sfx_stomp();
                update_hud();
            } else {
                damage_player();
            }
        }
    }
}

/* ======================== RENDER ======================== */
static void render_scene(void) {
    REG_BG1HOFS = (u16)(g_cam_x & 511);
    REG_BG0HOFS = (u16)((g_cam_x >> 2) & 255);

    int oam_idx = 0;

    if (g_state == STATE_TITLE) {
        /* Animated showcase grounded neatly on the grass meadow (y=120 -> feet at y=136) */
        int bounce = ((g_frame >> 4) & 1) ? -3 : 0;
        oam_set16(oam_idx++, 86,  120 + bounce, SP_LOSENTO_IDLE, PAL_LOSENTO_NORM, 0, 1);
        oam_set16(oam_idx++, 114, 120,          SP_APPLE_GREEN,  PAL_GREEN_APPLE,  0, 1);
        oam_set16(oam_idx++, 134, 120,          SP_APPLE_RED,    PAL_RED_APPLE,    0, 1);
        oam_set16(oam_idx++, 162, 102 + bounce, ((g_frame >> 4) & 1) ? SP_BIRD_1 : SP_BIRD_2, PAL_BIRD, 1, 1);
        for (int i = oam_idx; i < 128; i++) OAM_MEM[i].attr0 = ATTR0_HIDE;
        return;
    }

    /* Render Items */
    for (int i = 0; i < MAX_ITEMS; i++) {
        Item *it = &g_items[i];
        if (!it->active) continue;
        int sx = (it->x >> FP_SHIFT) - g_cam_x;
        int sy = (it->y >> FP_SHIFT);
        int tile = (it->type == ITEM_GREEN_APPLE) ? SP_APPLE_GREEN :
                   (it->type == ITEM_RED_APPLE)   ? SP_APPLE_RED : SP_STAR;
        int pal  = (it->type == ITEM_GREEN_APPLE) ? PAL_GREEN_APPLE :
                   (it->type == ITEM_RED_APPLE)   ? PAL_RED_APPLE : 8;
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

    /* Render Fireballs */
    for (int i = 0; i < 2; i++) {
        Fireball *fb = &g_fireballs[i];
        if (!fb->active) continue;
        int sx = (fb->x >> FP_SHIFT) - g_cam_x;
        int sy = (fb->y >> FP_SHIFT);
        oam_set16(oam_idx++, sx, sy, SP_FIREBALL, PAL_RED_APPLE, (g_frame >> 2) & 1, 0);
    }

    /* Render Losento (blinks gently when invulnerable) */
    if ((g_player.invuln & 4) == 0) {
        int sx = (g_player.x >> FP_SHIFT) - g_cam_x;
        int sy = (g_player.y >> FP_SHIFT);
        int p_tile = !g_player.on_ground ? SP_LOSENTO_JUMP :
                     (((g_player.anim >> 3) & 1) ? SP_LOSENTO_WALK : SP_LOSENTO_IDLE);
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
    hud_print(11, 3, "LOSENTO", 4);
    hud_print(7,  5, "ATARI RETRO HUB", 1);
    hud_print(6, 15, "PRESS START OR A", 2);
}

/* ======================== MAIN ======================== */
int main(void) {
    /* Configure Mode 0 with BG0 (sky), BG1 (level), BG2 (HUD), OBJ (1D) */
    REG_DISPCNT = DCNT_MODE0 | DCNT_BG0 | DCNT_BG1 | DCNT_BG2 | DCNT_OBJ | DCNT_OBJ_1D;
    REG_BG0CNT  = BG_PRIO(3) | BG_CBB(0) | BG_SBB(SBB_BG0_SKY) | BG_4BPP | BG_SIZE_32x32;
    REG_BG1CNT  = BG_PRIO(2) | BG_CBB(0) | BG_SBB(SBB_BG1_MAP) | BG_4BPP | BG_SIZE_64x32;
    REG_BG2CNT  = BG_PRIO(0) | BG_CBB(0) | BG_SBB(SBB_BG2_HUD) | BG_4BPP | BG_SIZE_32x32;

    REG_BG0HOFS = 0;
    REG_BG0VOFS = 0;
    REG_BG1HOFS = 0;
    REG_BG1VOFS = 0;
    REG_BG2HOFS = 0;
    REG_BG2VOFS = 0;
    load_all_graphics();
    sound_init();
    oam_clear();
    show_title();

    while (1) {
        wait_vblank();
        g_frame++;
        g_keys_prev = g_keys_now;
        g_keys_now = (u16)(~REG_KEYINPUT);

        if (g_state == STATE_TITLE) {
            /* Gentle blink for PRESS START prompt */
            if (((g_frame >> 5) & 1) == 0) {
                hud_print(6, 15, "PRESS START OR A", 2);
            } else {
                hud_print(6, 15, "                ", 1);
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
            if (g_state_timer > 20 && (key_pressed(KEY_START) || key_pressed(KEY_A))) {
                g_state = STATE_PLAYING;
                start_level(g_level + 1, 1);
            }
        } else if (g_state == STATE_VICTORY || g_state == STATE_GAMEOVER) {
            g_state_timer++;
            if (g_state_timer > 25 && (key_pressed(KEY_START) || key_pressed(KEY_A))) {
                g_score = 0;
                g_state = STATE_PLAYING;
                start_level(0, 0);
            }
        }

        render_scene();
    }

    return 0;
}
