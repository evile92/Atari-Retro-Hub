#include "gba_regs.h"
#include "assets.h"

/* ---------- Minimal EABI integer division helpers (zero libgcc needed) ---------- */
static unsigned long long udivmod32(u32 n, u32 d) {
    if (d == 0) return 0;
    u32 q = 0;
    u32 r = 0;
    for (int i = 31; i >= 0; i--) {
        r = (r << 1) | ((n >> i) & 1U);
        if (r >= d) {
            r -= d;
            q |= (1U << i);
        }
    }
    return ((unsigned long long)r << 32) | (unsigned long long)q;
}

u32 __aeabi_uidiv(u32 n, u32 d) {
    return (u32)udivmod32(n, d);
}

s32 __aeabi_idiv(s32 n, s32 d) {
    int neg = 0;
    u32 un, ud;
    if (n < 0) { neg = !neg; un = (u32)(-n); } else { un = (u32)n; }
    if (d < 0) { neg = !neg; ud = (u32)(-d); } else { ud = (u32)d; }
    u32 q = (u32)udivmod32(un, ud);
    return neg ? -(s32)q : (s32)q;
}

unsigned long long __aeabi_uidivmod(u32 n, u32 d) {
    return udivmod32(n, d);
}

unsigned long long __aeabi_idivmod(s32 n, s32 d) {
    int nneg = n < 0;
    int dneg = d < 0;
    u32 un = nneg ? (u32)(-n) : (u32)n;
    u32 ud = dneg ? (u32)(-d) : (u32)d;
    unsigned long long res = udivmod32(un, ud);
    s32 q = (s32)(res & 0xFFFFFFFFU);
    s32 r = (s32)(res >> 32);
    if (nneg ^ dneg) q = -q;
    if (nneg) r = -r;
    return ((unsigned long long)(u32)r << 32) | (unsigned long long)(u32)q;
}

static inline int iabs(int v) { return v < 0 ? -v : v; }
static inline int iclamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

/* ---------- PRNG ---------- */
static u32 g_rng = 0x1337BEEFu;
static u32 rng_next(void) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return g_rng;
}
static int rng_range(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (int)(rng_next() % (u32)(hi - lo + 1));
}

/* ---------- PSG Audio Engine ---------- */
static u8 g_sfx_seq = 0; /* 1=goal fanfare, 2=whistle, 3=miss */
static u16 g_sfx_tick = 0;

static void init_sound(void) {
    REG_SOUNDCNT_X = 0x0080; /* Master sound ON */
    REG_SOUNDCNT_L = 0xFF77; /* Enable Ch 1, 2, 4 L+R, max volume */
    REG_SOUNDCNT_H = 0x0002; /* PSG 100% volume */
}

static void sfx_tone1(u16 sweep, u16 env, u16 freq_flags) {
    REG_SOUND1CNT_L = sweep;
    REG_SOUND1CNT_H = env;
    REG_SOUND1CNT_X = freq_flags | 0x8000;
}

static void sfx_tone2(u16 env, u16 freq_flags) {
    REG_SOUND2CNT_L = env;
    REG_SOUND2CNT_H = freq_flags | 0x8000;
}

static void sfx_noise(u16 env, u16 poly) {
    REG_SOUND4CNT_L = env;
    REG_SOUND4CNT_H = poly | 0x8000;
}

static void sfx_tick(void) {
    sfx_tone1(0x0000, 0xA180, 1520);
}

static void sfx_lock(void) {
    sfx_tone1(0x0015, 0xD280, 1620);
}

static void sfx_kick(void) {
    sfx_tone1(0x005B, 0xF280, 960);
    sfx_noise(0xB100, 0x0052);
}

static void sfx_save(void) {
    sfx_tone1(0x0037, 0xE280, 1180);
    sfx_noise(0xD200, 0x0063);
}

static void sfx_post(void) {
    sfx_tone1(0x0000, 0xF480, 1785);
    sfx_tone2(0xC380, 1650);
}

static void sfx_start_whistle(void) {
    g_sfx_seq = 2;
    g_sfx_tick = 0;
}

static void sfx_start_goal(void) {
    g_sfx_seq = 1;
    g_sfx_tick = 0;
    /* Stadium crowd roar burst */
    sfx_noise(0xD700, 0x0045);
}

static void sfx_start_miss(void) {
    g_sfx_seq = 3;
    g_sfx_tick = 0;
}

static void update_audio(void) {
    if (g_sfx_seq == 0) return;
    g_sfx_tick++;

    if (g_sfx_seq == 1) {
        /* GOAL fanfare arpeggio + crowd swell */
        if (g_sfx_tick == 1)  sfx_tone2(0xE380, 1546); /* C5 */
        if (g_sfx_tick == 7)  sfx_tone2(0xE380, 1650); /* E5 */
        if (g_sfx_tick == 13) sfx_tone2(0xE380, 1714); /* G5 */
        if (g_sfx_tick == 19) sfx_tone2(0xF680, 1798); /* C6 */
        if (g_sfx_tick == 28) sfx_noise(0xA600, 0x0056);
        if (g_sfx_tick > 52)  g_sfx_seq = 0;
    } else if (g_sfx_seq == 2) {
        /* Sharp referee whistle trill */
        if (g_sfx_tick == 1 || g_sfx_tick == 5 || g_sfx_tick == 9 || g_sfx_tick == 13) {
            sfx_tone1(0x0000, 0xC180, (g_sfx_tick & 4) ? 1860 : 1835);
        }
        if (g_sfx_tick > 18) g_sfx_seq = 0;
    } else if (g_sfx_seq == 3) {
        /* Descending miss sigh */
        if (g_sfx_tick == 1)  sfx_tone2(0xC380, 1340);
        if (g_sfx_tick == 11) sfx_tone2(0xB480, 1180);
        if (g_sfx_tick > 24)  g_sfx_seq = 0;
    }
}

/* ---------- HDMA Sky Gradient Buffer (IWRAM) ---------- */
static u16 g_sky_grad[SCREEN_H] __attribute__((aligned(4)));

static void build_sky_gradient(void) {
    for (int y = 0; y < SCREEN_H; y++) {
        if (y < 80) {
            /* Rich midnight sky zenith -> stadium dusk glow */
            int r = 1 + (y * 9) / 80;
            int g = 2 + (y * 13) / 80;
            int b = 7 + (y * 17) / 80;
            g_sky_grad[y] = RGB15(r, g, b);
        } else {
            g_sky_grad[y] = RGB15(2, 10, 4);
        }
    }
}

static void start_hdma_sky(void) {
    REG_DMA0CNT_H = 0;
    BG_PALETTE[0] = g_sky_grad[0];
    REG_DMA0SAD = (u32)&g_sky_grad[1];
    REG_DMA0DAD = (u32)&BG_PALETTE[0];
    REG_DMA0CNT_L = 1;
    REG_DMA0CNT_H = DMA_HDMA_16;
}

/* ---------- HUD Helpers (BG0) ---------- */
static void hud_clear(void) {
    volatile u16 *sb = SCREENBLOCK(SBB_BG0_HUD);
    for (int i = 0; i < 32 * 32; i++) sb[i] = 0;
}

static void hud_put(int tx, int ty, u16 tile, int palbank) {
    if (tx < 0 || tx >= 30 || ty < 0 || ty >= 20) return;
    SCREENBLOCK(SBB_BG0_HUD)[ty * 32 + tx] = (u16)(tile | ((palbank & 15) << 12));
}

static void hud_str(int tx, int ty, const char *s, int palbank) {
    while (*s && tx < 30) {
        int t = char_to_tile(*s);
        hud_put(tx, ty, (u16)t, palbank);
        tx++;
        s++;
    }
}

static void hud_str_center(int ty, const char *s, int palbank) {
    int len = 0;
    while (s[len]) len++;
    hud_str((30 - len) / 2, ty, s, palbank);
}

static void hud_num(int tx, int ty, int val, int palbank) {
    char buf[8];
    int i = 0;
    if (val < 0) val = 0;
    if (val == 0) {
        hud_put(tx, ty, TILE_0, palbank);
        return;
    }
    while (val > 0 && i < 7) {
        buf[i++] = (char)('0' + (val % 10));
        val /= 10;
    }
    while (i > 0) {
        hud_put(tx++, ty, (u16)char_to_tile(buf[--i]), palbank);
    }
}

static void hud_panel(int x, int y, int w, int h) {
    for (int py = y; py < y + h; py++) {
        for (int px = x; px < x + w; px++) {
            u16 tile = TILE_HUD_BG;
            if (py == y) tile = TILE_HUD_BORDER_T;
            else if (py == y + h - 1) tile = TILE_HUD_BORDER_B;
            else if (px == x) tile = TILE_HUD_BORDER_L;
            else if (px == x + w - 1) tile = TILE_HUD_BORDER_R;
            hud_put(px, py, tile, 0);
        }
    }
}

/* ---------- OAM Shadow Buffer ---------- */
static OBJ_ATTR g_oam[128];

static void oam_clear(void) {
    for (int i = 0; i < 128; i++) {
        g_oam[i].attr0 = ATTR0_HIDE;
        g_oam[i].attr1 = 0;
        g_oam[i].attr2 = 0;
    }
}

static void oam_flush(void) {
    for (int i = 0; i < 128; i++) {
        OAM_MEM[i].attr0 = g_oam[i].attr0;
        OAM_MEM[i].attr1 = g_oam[i].attr1;
        OAM_MEM[i].attr2 = g_oam[i].attr2;
    }
}

static void set_ball_affine(u8 angle, int inv_scale_q8) {
    s32 s = gba_sin(angle);
    s32 c = gba_cos(angle);
    s16 pa = (s16)((c * inv_scale_q8) >> 8);
    s16 pb = (s16)((-s * inv_scale_q8) >> 8);
    s16 pc = (s16)((s * inv_scale_q8) >> 8);
    s16 pd = (s16)((c * inv_scale_q8) >> 8);
    OAM_AFFINE[0].pa = pa;
    OAM_AFFINE[0].pb = pb;
    OAM_AFFINE[0].pc = pc;
    OAM_AFFINE[0].pd = pd;
}

static void set_sprite_reg(int slot, int x, int y, u16 shape, u16 size, u16 tile, int palbank, int prio, int hflip, int blend) {
    if (slot < 0 || slot >= 128) return;
    g_oam[slot].attr0 = ATTR0_Y(y) | ATTR0_4BPP | shape | (blend ? ATTR0_BLEND : 0);
    g_oam[slot].attr1 = ATTR1_X(x) | size | (hflip ? ATTR1_HFLIP : 0);
    g_oam[slot].attr2 = ATTR2_ID(tile) | ATTR2_PALBANK(palbank) | ATTR2_PRIO(prio);
}

/* ---------- Particles ---------- */
#define MAX_PARTICLES 28
typedef struct {
    int active;
    int x, y;     /* 8.8 fixed */
    int vx, vy;   /* 8.8 fixed */
    int life;
    u16 tile;
    u8 palbank;
} Particle;

static Particle g_parts[MAX_PARTICLES];

static void clear_particles(void) {
    for (int i = 0; i < MAX_PARTICLES; i++) g_parts[i].active = 0;
}

static void spawn_burst(int sx, int sy, int count, u16 tile, int palbank, int speed_q8) {
    int spawned = 0;
    for (int i = 0; i < MAX_PARTICLES && spawned < count; i++) {
        if (g_parts[i].active) continue;
        g_parts[i].active = 1;
        g_parts[i].x = sx << 8;
        g_parts[i].y = sy << 8;
        g_parts[i].vx = rng_range(-speed_q8, speed_q8);
        g_parts[i].vy = rng_range(-speed_q8 - 180, -80);
        g_parts[i].life = rng_range(22, 56);
        g_parts[i].tile = tile;
        g_parts[i].palbank = (u8)palbank;
        spawned++;
    }
}

static void update_particles(void) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!g_parts[i].active) continue;
        g_parts[i].x += g_parts[i].vx;
        g_parts[i].y += g_parts[i].vy;
        g_parts[i].vy += 22;
        g_parts[i].life--;
        if (g_parts[i].life <= 0) g_parts[i].active = 0;
    }
}

/* ---------- Game State ---------- */
typedef enum {
    ST_TITLE = 0,
    ST_INTRO,
    ST_KICK_AIM,
    ST_KICK_POWER,
    ST_KICK_RUNUP,
    ST_SAVE_PREP,
    ST_SAVE_RUNUP,
    ST_BALL_FLIGHT,
    ST_OUTCOME,
    ST_END
} GameState;

typedef enum {
    OUT_NONE = 0,
    OUT_GOAL,
    OUT_SAVE,
    OUT_POST,
    OUT_WIDE,
    OUT_HIGH
} OutcomeType;

/* Difficulty: 0=ROOKIE, 1=PRO, 2=LEGEND */
static int g_diff = 1;
static GameState g_state = ST_TITLE;
static int g_state_timer = 0;
static int g_frame = 0;

/* Match tracking */
static int g_is_player_kick = 1; /* 1 = YOU kick, 0 = CPU kicks (YOU save) */
static int g_you_score = 0;
static int g_cpu_score = 0;
static int g_you_kicks = 0;
static int g_cpu_kicks = 0;
static int g_you_saves = 0;
static u8  g_you_hist[5]; /* 0=pending, 1=goal, 2=miss/save */
static u8  g_cpu_hist[5];
static int g_round_num = 1;
static int g_sudden_death = 0;

/* Aim / Power / Curve */
static int g_aim_x = 120;
static int g_aim_y = 58;
static int g_curve = 0; /* -1=LEFT, 0=STRAIGHT, +1=RIGHT */
static int g_power = 0; /* 0..100 */
static int g_power_dir = 1;

/* Shot Physics (8.8 fixed) */
static int g_bx = SPOT_X << 8;
static int g_by = 0;
static int g_bz = 0;
static int g_bvx = 0;
static int g_bvy = 0;
static int g_bvz = 0;
static int g_bcurve_acc = 0;
static int g_bgrav = 0;
static u8  g_ball_angle = 0;
static int g_ball_spin = 0;
static int g_ball_rebounded = 0;
static int g_ball_in_net = 0;

/* Goalkeeper */
static int g_gk_x = 120 << 8;
static int g_gk_y = 70 << 8;
static int g_gk_target_x = 120;
static int g_gk_target_y = 70;
static int g_gk_dive_zone = 0; /* 0=center, 1=L-high, 2=L-low, 3=R-high, 4=R-low */
static int g_gk_diving = 0;
static int g_gk_anim = 0;
static int g_gk_hflip = 0;

/* Striker */
static int g_str_x = 108;
static int g_str_y = 114;
static int g_str_frame = 0;

/* Player dive input cue for save mode */
static int g_cpu_shot_x = 120;
static int g_cpu_shot_y = 60;
static int g_cpu_shot_curve = 0;
static int g_cpu_shot_power = 65;
static int g_save_zone_sel = 0; /* 0=center, 1=L-high, 2=L-low, 3=R-high, 4=R-low */
static int g_cue_visible = 0;

/* Effects */
static OutcomeType g_outcome = OUT_NONE;
static int g_shake_timer = 0;
static int g_net_shake = 0;
static int g_cheer_timer = 0;

static void reset_positions(void) {
    g_bx = SPOT_X << 8;
    g_by = 0;
    g_bz = 0;
    g_bvx = 0;
    g_bvy = 0;
    g_bvz = 0;
    g_bcurve_acc = 0;
    g_bgrav = 0;
    g_ball_angle = 0;
    g_ball_spin = 0;
    g_ball_rebounded = 0;
    g_ball_in_net = 0;

    g_gk_x = 120 << 8;
    g_gk_y = 69 << 8;
    g_gk_target_x = 120;
    g_gk_target_y = 69;
    g_gk_dive_zone = 0;
    g_gk_diving = 0;
    g_gk_anim = 0;
    g_gk_hflip = 0;

    g_str_x = 104;
    g_str_y = 114;
    g_str_frame = 0;
    g_cue_visible = 0;
}

static void start_new_match(void) {
    g_you_score = 0;
    g_cpu_score = 0;
    g_you_kicks = 0;
    g_cpu_kicks = 0;
    g_you_saves = 0;
    g_round_num = 1;
    g_sudden_death = 0;
    g_is_player_kick = 1;
    for (int i = 0; i < 5; i++) {
        g_you_hist[i] = 0;
        g_cpu_hist[i] = 0;
    }
    g_aim_x = 120;
    g_aim_y = 58;
    g_curve = 0;
    g_power = 0;
    g_power_dir = 1;
    g_outcome = OUT_NONE;
    clear_particles();
    reset_positions();
    g_state = ST_INTRO;
    g_state_timer = 60;
    sfx_start_whistle();
}

static int zone_to_x(int zone) {
    switch (zone) {
        case 1: return 74;
        case 2: return 74;
        case 3: return 166;
        case 4: return 166;
        default: return 120;
    }
}

static int zone_to_y(int zone) {
    switch (zone) {
        case 1: return 55;
        case 2: return 71;
        case 3: return 55;
        case 4: return 71;
        default: return 65;
    }
}

static void apply_gk_dive(int zone) {
    g_gk_dive_zone = zone;
    g_gk_diving = 1;
    g_gk_target_x = zone_to_x(zone);
    g_gk_target_y = zone_to_y(zone);
    if (zone == 1) { g_gk_anim = 2; g_gk_hflip = 0; }
    else if (zone == 2) { g_gk_anim = 3; g_gk_hflip = 0; }
    else if (zone == 3) { g_gk_anim = 2; g_gk_hflip = 1; }
    else if (zone == 4) { g_gk_anim = 3; g_gk_hflip = 1; }
    else { g_gk_anim = 4; g_gk_hflip = 0; }
}

static void launch_ball(int target_x, int target_y, int curve, int power) {
    /* Flight time frames: 23 (rocket) to 36 (soft) */
    int flight_frames = 36 - (power * 13) / 100;
    if (flight_frames < 22) flight_frames = 22;

    /* Danger zone overshoot/inaccuracy when power > 92 */
    int err_x = 0;
    int err_y = 0;
    if (power > 92) {
        err_y = -((power - 89) * 3); /* rockets sky higher */
        err_x = rng_range(-10, 10);
    } else if (power < 22) {
        err_y = 8;
    }

    int final_x = target_x + err_x;
    int final_y = iclamp(target_y + err_y, 12, GOAL_LINE_Y);

    /* Forward velocity in 8.8 fixed to reach z=256 in flight_frames */
    g_bx = SPOT_X << 8;
    g_by = 0;
    g_bz = 0;
    g_bvz = (256 << 8) / flight_frames;

    /* Curve acceleration (Magnus bend) */
    int curve_shift = curve * 42; /* final px offset bend */
    g_bcurve_acc = curve * (g_diff == 2 ? 18 : 16);
    int curve_disp = (g_bcurve_acc * flight_frames * flight_frames) / 2;
    (void)curve_shift;

    g_bvx = (((final_x - SPOT_X) << 8) - curve_disp) / flight_frames;

    /* Vertical height at z=256: goal_y=84 => h=0, goal_y=39 => h=45 */
    int target_h = GOAL_LINE_Y - final_y;
    if (target_h < 0) target_h = 0;

    /* Subtle gravity arc (loftier on softer shots, flatter on rockets) */
    g_bgrav = 26 + ((100 - power) * 20) / 100;
    g_bvy = ((target_h << 8) + (g_bgrav * flight_frames * flight_frames) / 2) / flight_frames;

    g_ball_spin = curve != 0 ? (curve * 16) : 10;
    g_ball_rebounded = 0;
    g_ball_in_net = 0;
    g_str_frame = 2; /* follow-through */
    sfx_kick();
    spawn_burst(SPOT_X, SPOT_Y + 2, 6, OBJ_TILE_PUFF, 5, 160);
}

static void pick_cpu_keeper_dive(void) {
    /* AI chooses smart dive based on difficulty */
    int target_zone = 0;
    if (g_aim_x < 100) {
        target_zone = g_aim_y < 63 ? 1 : 2;
    } else if (g_aim_x > 140) {
        target_zone = g_aim_y < 63 ? 3 : 4;
    } else {
        target_zone = 0;
    }

    int read_pct = (g_diff == 0) ? 28 : (g_diff == 1 ? 50 : 72);
    if (rng_range(1, 100) <= read_pct) {
        apply_gk_dive(target_zone);
    } else {
        apply_gk_dive(rng_range(0, 4));
    }
}

static void plan_cpu_shot(void) {
    /* CPU picks a lively realistic corner or center shot */
    int z = rng_range(0, 4);
    if (g_diff == 0) {
        g_cpu_shot_x = zone_to_x(z) + rng_range(-8, 8);
        g_cpu_shot_y = zone_to_y(z) + rng_range(-4, 6);
        g_cpu_shot_curve = 0;
        g_cpu_shot_power = rng_range(40, 68);
    } else if (g_diff == 1) {
        g_cpu_shot_x = iclamp(zone_to_x(z) + rng_range(-10, 10), 60, 180);
        g_cpu_shot_y = iclamp(zone_to_y(z) + rng_range(-8, 6), 44, 81);
        g_cpu_shot_curve = rng_range(-1, 1);
        g_cpu_shot_power = rng_range(55, 84);
    } else {
        /* Legend aims tight into corners with occasional miss risk */
        int tight_x = (z == 1 || z == 2) ? rng_range(58, 82) : ((z == 3 || z == 4) ? rng_range(158, 182) : rng_range(108, 132));
        int tight_y = (z == 1 || z == 3) ? rng_range(43, 57) : ((z == 2 || z == 4) ? rng_range(68, 81) : rng_range(50, 72));
        g_cpu_shot_x = tight_x;
        g_cpu_shot_y = tight_y;
        g_cpu_shot_curve = rng_range(-1, 1);
        g_cpu_shot_power = rng_range(68, 95);
    }
    g_save_zone_sel = 0;
}

static void record_outcome(OutcomeType out) {
    g_outcome = out;
    g_state = ST_OUTCOME;
    g_state_timer = (out == OUT_GOAL) ? 105 : 85;

    if (g_is_player_kick) {
        if (g_you_kicks < 5) g_you_hist[g_you_kicks] = (out == OUT_GOAL) ? 1 : 2;
        g_you_kicks++;
        if (out == OUT_GOAL) g_you_score++;
    } else {
        if (g_cpu_kicks < 5) g_cpu_hist[g_cpu_kicks] = (out == OUT_GOAL) ? 1 : 2;
        g_cpu_kicks++;
        if (out == OUT_GOAL) g_cpu_score++;
        if (out == OUT_SAVE) g_you_saves++;
    }

    if (out == OUT_GOAL) {
        g_cheer_timer = 100;
        g_net_shake = 22;
        g_shake_timer = 12;
        sfx_start_goal();
        spawn_burst(g_bx >> 8, 56, 20, OBJ_TILE_PARTICLE, 5, 320);
    } else if (out == OUT_SAVE) {
        g_gk_anim = 5;
        g_gk_hflip = 0;
        g_shake_timer = 8;
        sfx_save();
        spawn_burst(g_bx >> 8, (GOAL_LINE_Y - (g_by >> 8)), 10, OBJ_TILE_SPARK, 4, 240);
    } else if (out == OUT_POST) {
        g_shake_timer = 14;
        sfx_post();
        spawn_burst(g_bx >> 8, (GOAL_LINE_Y - (g_by >> 8)), 14, OBJ_TILE_SPARK, 5, 310);
    } else {
        sfx_start_miss();
    }
}

static int check_match_finished(void) {
    if (!g_sudden_death) {
        int you_rem = 5 - g_you_kicks;
        int cpu_rem = 5 - g_cpu_kicks;
        /* Early mathematical clinch */
        if (g_you_score > g_cpu_score + cpu_rem) return 1;
        if (g_cpu_score > g_you_score + you_rem) return 1;
        if (g_you_kicks >= 5 && g_cpu_kicks >= 5) {
            if (g_you_score != g_cpu_score) return 1;
            g_sudden_death = 1;
        }
    } else {
        /* Sudden death finishes after both teams take equal kicks and scores differ */
        if (g_you_kicks == g_cpu_kicks && g_you_score != g_cpu_score) return 1;
    }
    return 0;
}

static void advance_turn(void) {
    if (check_match_finished()) {
        g_state = ST_END;
        g_state_timer = 0;
        if (g_you_score > g_cpu_score) {
            g_cheer_timer = 180;
            sfx_start_goal();
            spawn_burst(120, 62, 24, OBJ_TILE_PARTICLE, 5, 340);
        } else {
            sfx_start_miss();
        }
        return;
    }

    g_is_player_kick = !g_is_player_kick;
    if (g_is_player_kick) g_round_num++;
    reset_positions();
    g_outcome = OUT_NONE;
    g_state = ST_INTRO;
    g_state_timer = 52;
    sfx_start_whistle();
}

static void resolve_goal_line_collision(void) {
    int sx = g_bx >> 8;
    int z_px = g_bz >> 8;
    int gy = SPOT_Y - (((SPOT_Y - GOAL_LINE_Y) * z_px) >> 8);
    int sy = gy - (g_by >> 8);

    /* Goalkeeper collision box (generous gloves reach for exciting saves) */
    int gkx = g_gk_x >> 8;
    int gky = g_gk_y >> 8;
    int rx = g_gk_diving ? (g_gk_dive_zone == 0 ? 11 : 19) : 10;
    int ry = g_gk_diving ? (g_gk_dive_zone == 0 ? 19 : 13) : 15;
    if (iabs(sx - gkx) <= rx && iabs(sy - gky) <= ry) {
        g_bvx = sx < gkx ? -320 : 320;
        g_bvy = 260;
        g_bvz = -520;
        g_bgrav = 26;
        g_ball_rebounded = 1;
        record_outcome(OUT_SAVE);
        return;
    }

    /* Woodwork (Posts & Crossbar exact visual edges) */
    int on_left_post  = (sx >= 50 && sx <= 57 && sy >= 35 && sy <= 85);
    int on_right_post = (sx >= 183 && sx <= 190 && sy >= 35 && sy <= 85);
    int on_crossbar   = (sy >= 33 && sy <= 40 && sx >= 50 && sx <= 190);
    if (on_left_post || on_right_post || on_crossbar) {
        g_bvx = on_left_post ? 380 : (on_right_post ? -380 : rng_range(-180, 180));
        g_bvy = on_crossbar ? 340 : 190;
        g_bvz = -600;
        g_bgrav = 28;
        g_ball_rebounded = 1;
        record_outcome(OUT_POST);
        return;
    }

    /* Inside Goal Mouth */
    if (sx > 57 && sx < 183 && sy > 40 && sy <= 85) {
        g_bvx /= 4;
        g_bvy = -120;
        g_bvz = 260;
        g_bgrav = 22;
        g_ball_in_net = 1;
        g_ball_rebounded = 1;
        record_outcome(OUT_GOAL);
        return;
    }

    /* Missed Wide or High */
    g_ball_rebounded = 1;
    if (sy <= 40) record_outcome(OUT_HIGH);
    else record_outcome(OUT_WIDE);
}

/* ---------- HUD Drawing per State ---------- */
static void draw_scoreboard(void) {
    /* Compact top broadcast pill: YOU [dots] score - score [dots] CPU */
    hud_panel(1, 0, 28, 3);
    hud_str(2, 1, "YOU", 0);
    hud_num(12, 1, g_you_score, 4);
    hud_str(14, 1, "-", 0);
    hud_num(16, 1, g_cpu_score, 4);
    hud_str(25, 1, "CPU", 0);

    /* 5-kick dot trackers */
    for (int i = 0; i < 5; i++) {
        u16 yt = g_you_hist[i] == 1 ? TILE_CIRCLE_FULL : (g_you_hist[i] == 2 ? TILE_CROSS : TILE_CIRCLE_EMPTY);
        u16 ct = g_cpu_hist[i] == 1 ? TILE_CIRCLE_FULL : (g_cpu_hist[i] == 2 ? TILE_CROSS : TILE_CIRCLE_EMPTY);
        hud_put(6 + i, 1, yt, 0);
        hud_put(19 + i, 1, ct, 0);
    }

    /* Subtle round / sudden-death label on row 2 center */
    if (g_sudden_death) {
        hud_str_center(2, "SUDDEN DEATH", 4);
    } else {
        hud_str(12, 2, "RD", 0);
        hud_num(15, 2, g_round_num, 4);
        hud_str(16, 2, "/5", 0);
    }
}

static void draw_power_meter(void) {
    /* Centered 14-tile power bar at ty = 17 */
    int bx = 8;
    hud_str_center(16, "POWER", 4);
    for (int i = 0; i < 14; i++) {
        int seg_start = (i * 100) / 14;
        int seg_end = ((i + 1) * 100) / 14;
        int filled = 0;
        if (g_power >= seg_end) filled = 8;
        else if (g_power > seg_start) filled = ((g_power - seg_start) * 8) / (seg_end - seg_start);
        int pal = 5;
        if (i < 5) pal = 5;      /* emerald/yellow zone */
        else if (i >= 12) pal = 0; /* red edge indicator */
        hud_put(bx + i, 17, (u16)(TILE_BAR_FILL_BASE + filled), pal);
    }
    hud_put(bx + 7, 18, TILE_BAR_SWEET, 5);
    hud_put(bx + 8, 18, TILE_BAR_SWEET, 5);
    hud_put(bx + 9, 18, TILE_BAR_SWEET, 5);
    hud_str_center(19, "A: SHOOT!", 0);
}

static void draw_hud(void) {
    hud_clear();

    if (g_state == ST_TITLE) {
        hud_str_center(3, "STELLAR KICK", 4);
        hud_panel(6, 13, 18, 5);
        hud_str_center(14, "DIFFICULTY", 0);
        const char *dnames[3] = { "< ROOKIE >", "<   PRO  >", "< LEGEND >" };
        hud_str_center(15, dnames[g_diff], 4);
        if ((g_frame / 20) & 1) {
            hud_str_center(16, "PRESS A OR START", 0);
        }
        return;
    }

    draw_scoreboard();

    if (g_state == ST_INTRO) {
        hud_panel(7, 11, 16, 4);
        if (g_sudden_death) hud_str_center(12, "SUDDEN DEATH", 4);
        else {
            hud_str(11, 12, "ROUND", 0);
            hud_num(17, 12, g_round_num, 4);
        }
        hud_str_center(13, g_is_player_kick ? "YOUR KICK!" : "YOUR SAVE!", g_is_player_kick ? 4 : 5);
    } else if (g_state == ST_KICK_AIM) {
        if (g_curve < 0) hud_str_center(17, "CURVE: < LEFT", 5);
        else if (g_curve > 0) hud_str_center(17, "CURVE: RIGHT >", 5);
        else hud_str_center(17, "CURVE: STRAIGHT", 0);
        hud_str_center(18, "D-PAD:AIM  L/R:CURVE", 0);
        hud_str_center(19, "A: LOCK AIM", 4);
    } else if (g_state == ST_KICK_POWER) {
        draw_power_meter();
    } else if (g_state == ST_SAVE_PREP || g_state == ST_SAVE_RUNUP) {
        hud_str_center(17, "KEEPER MODE", 5);
        hud_str_center(18, "D-PAD: PICK DIVE", 0);
        hud_str_center(19, "A: DIVE NOW", 4);
    } else if (g_state == ST_OUTCOME) {
        const char *msg = "MISS!";
        int pal = 0;
        switch (g_outcome) {
            case OUT_GOAL: msg = "GOAL!";  pal = 4; break;
            case OUT_SAVE: msg = "SAVED!"; pal = 5; break;
            case OUT_POST: msg = "POST!";  pal = 4; break;
            case OUT_HIGH: msg = "HIGH!";  pal = 0; break;
            default:       msg = "WIDE!";  pal = 0; break;
        }
        hud_panel(9, 12, 12, 3);
        hud_str_center(13, msg, pal);
    } else if (g_state == ST_END) {
        hud_panel(4, 8, 22, 8);
        if (g_you_score > g_cpu_score) {
            hud_str_center(9, "CHAMPION!", 4);
        } else {
            hud_str_center(9, "FULL TIME", 0);
        }
        hud_str(9, 11, "YOU", 0);
        hud_num(13, 11, g_you_score, 4);
        hud_str(15, 11, "-", 0);
        hud_num(17, 11, g_cpu_score, 4);
        hud_str(19, 11, "CPU", 0);

        hud_str(10, 12, "SAVES:", 0);
        hud_num(17, 12, g_you_saves, 5);

        hud_str_center(14, "A: REMATCH  ST:TITLE", 4);
    }
}

/* ---------- Crowd & Ambient Lighting ---------- */
static void update_stadium_lights(void) {
    /* Subtle floodlight halo shimmer */
    int halo = 26 + ((g_frame >> 3) & 3);
    BG_PALETTE[16 + 7] = RGB15(halo, halo, 18);

    if (g_cheer_timer > 0) {
        g_cheer_timer--;
        int pulse = (g_frame >> 2) & 3;
        BG_PALETTE[16 + 10] = pulse == 0 ? RGB15(31, 30, 10) : RGB15(29, 7, 6);
        BG_PALETTE[16 + 11] = pulse == 1 ? RGB15(31, 31, 31) : RGB15(6, 17, 30);
        BG_PALETTE[16 + 12] = pulse == 2 ? RGB15(31, 14, 4)  : RGB15(30, 23, 5);
        BG_PALETTE[16 + 13] = pulse == 3 ? RGB15(10, 31, 14) : RGB15(19, 25, 31);
    } else {
        /* Gentle living camera-flash / scarf shimmer */
        BG_PALETTE[16 + 10] = RGB15(29, 7, 6);
        BG_PALETTE[16 + 11] = RGB15(6, 17, 30);
        BG_PALETTE[16 + 12] = RGB15(30, 23, 5);
        BG_PALETTE[16 + 13] = ((g_frame & 31) == 0) ? RGB15(31, 31, 31) : RGB15(19, 25, 31);
    }

    /* Screen & Goal Net Shake offsets */
    int sx = 0, sy = 0;
    if (g_shake_timer > 0) {
        g_shake_timer--;
        sx = (g_shake_timer & 2) ? 1 : -1;
        sy = (g_shake_timer & 1) ? 1 : -1;
    }
    int nx = sx, ny = sy;
    if (g_net_shake > 0) {
        g_net_shake--;
        int amp = (g_net_shake > 10) ? 2 : 1;
        nx += (g_net_shake & 2) ? amp : -amp;
        ny += (g_net_shake & 1) ? 1 : 0;
    }
    REG_BG1HOFS = (u16)nx;
    REG_BG1VOFS = (u16)ny;
    REG_BG2HOFS = (u16)sx;
    REG_BG2VOFS = (u16)sy;
    REG_BG3HOFS = (u16)sx;
    REG_BG3VOFS = (u16)sy;
}

/* ---------- Sprite Composition ---------- */
static void update_oam_sprites(void) {
    oam_clear();

    int z_px = iclamp(g_bz >> 8, 0, 280);
    int gy = SPOT_Y - (((SPOT_Y - GOAL_LINE_Y) * z_px) >> 8);
    int ball_sx = g_bx >> 8;
    int ball_sy = gy - (g_by >> 8);

    /* 0: Affine Soccer Ball (continuous rotation & perspective scaling!) */
    int inv_scale = 256 + ((256 * z_px) >> 8); /* 256 (1.0x) at spot -> 512 (0.5x) at goal */
    set_ball_affine(g_ball_angle, inv_scale);
    int ball_prio = g_ball_in_net ? 2 : 1;
    g_oam[0].attr0 = ATTR0_Y(ball_sy - 16) | ATTR0_4BPP | ATTR0_SQUARE | ATTR0_AFFINE_DBL;
    g_oam[0].attr1 = ATTR1_X(ball_sx - 16) | ATTR1_SIZE_16 | ATTR1_AFFINE_ID(0);
    g_oam[0].attr2 = ATTR2_ID(OBJ_TILE_BALL) | ATTR2_PALBANK(0) | ATTR2_PRIO(ball_prio);

    /* 1: Translucent Ground Shadow (blends cleanly onto emerald pitch) */
    set_sprite_reg(1, ball_sx - 8, gy - 3, ATTR0_WIDE, ATTR1_SIZE_16x8, OBJ_TILE_SHADOW, 4, 2, 0, 1);

    /* 2: Goalkeeper (32x32, palbank 1) */
    int gk_draw_frame = g_gk_diving ? g_gk_anim : ((g_frame >> 4) & 1);
    int gk_sx = (g_gk_x >> 8) - 16;
    int gk_sy = (g_gk_y >> 8) - 16;
    set_sprite_reg(2, gk_sx, gk_sy, ATTR0_SQUARE, ATTR1_SIZE_32,
                   (u16)(OBJ_TILE_GK_BASE + gk_draw_frame * 16), 1, 1, g_gk_hflip, 0);

    /* 3: Striker (hidden on title/end screens or after save mode idle? visible in play!) */
    if (g_state != ST_TITLE && g_state != ST_END) {
        int str_pal = g_is_player_kick ? 2 : 3;
        set_sprite_reg(3, g_str_x, g_str_y, ATTR0_SQUARE, ATTR1_SIZE_32,
                       (u16)(OBJ_TILE_STR_BASE + g_str_frame * 16), str_pal, 1, 0, 0);
    }

    /* 4: Target Reticle (Aim / Power / Keeper Dive Zone) */
    if (g_state == ST_KICK_AIM || g_state == ST_KICK_POWER) {
        int blink = (g_state == ST_KICK_POWER && ((g_frame >> 2) & 1));
        if (!blink) {
            set_sprite_reg(4, g_aim_x - 8, g_aim_y - 8, ATTR0_SQUARE, ATTR1_SIZE_16,
                           OBJ_TILE_RETICLE, 4, 0, 0, 0);
        }
    } else if (g_state == ST_SAVE_PREP || g_state == ST_SAVE_RUNUP) {
        /* Show player's chosen dive reticle */
        int rx = zone_to_x(g_save_zone_sel);
        int ry = zone_to_y(g_save_zone_sel);
        set_sprite_reg(4, rx - 8, ry - 8, ATTR0_SQUARE, ATTR1_SIZE_16,
                       OBJ_TILE_RETICLE, 4, 0, 0, 0);

        /* Subtle CPU cue glint on Rookie/Pro before strike */
        if (g_cue_visible && ((g_frame >> 2) & 1)) {
            set_sprite_reg(5, g_cpu_shot_x - 4, g_cpu_shot_y - 4, ATTR0_SQUARE, ATTR1_SIZE_8,
                           OBJ_TILE_SPARK, 5, 0, 0, 0);
        }
    }

    /* 5: Curve chevron beside ball during aiming */
    if ((g_state == ST_KICK_AIM || g_state == ST_KICK_POWER) && g_curve != 0) {
        int ax = g_curve > 0 ? SPOT_X + 14 : SPOT_X - 22;
        int ay = SPOT_Y - 4;
        set_sprite_reg(5, ax, ay, ATTR0_SQUARE, ATTR1_SIZE_8,
                       OBJ_TILE_ARROW, 4, 0, g_curve < 0 ? 1 : 0, 0);
    }

    /* 6..33: Particles (confetti, sparks, turf puffs) */
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!g_parts[i].active) continue;
        int px = g_parts[i].x >> 8;
        int py = g_parts[i].y >> 8;
        if (px < -8 || px > SCREEN_W || py < -8 || py > SCREEN_H) continue;
        int pbank = (g_parts[i].tile == OBJ_TILE_PARTICLE) ? (5 - (i & 1)) : g_parts[i].palbank;
        set_sprite_reg(6 + i, px, py, ATTR0_SQUARE, ATTR1_SIZE_8,
                       g_parts[i].tile, pbank, 0, 0, 0);
    }
}

/* ---------- Main Game Update ---------- */
static u16 g_prev_keys = 0;

static void update_game(void) {
    u16 keys = (u16)(~REG_KEYINPUT & 0x03FF);
    u16 pressed = (u16)(keys & ~g_prev_keys);
    g_prev_keys = keys;
    g_frame++;

    update_particles();
    update_audio();
    update_stadium_lights();

    /* Goalkeeper smooth glide during dive */
    if (g_gk_diving) {
        int tx = g_gk_target_x << 8;
        int ty = g_gk_target_y << 8;
        g_gk_x += (tx - g_gk_x) / 5;
        g_gk_y += (ty - g_gk_y) / 5;
    }

    switch (g_state) {
        case ST_TITLE:
            if (pressed & (KEY_LEFT | KEY_UP)) {
                g_diff = (g_diff + 2) % 3;
                sfx_tick();
            } else if (pressed & (KEY_RIGHT | KEY_DOWN)) {
                g_diff = (g_diff + 1) % 3;
                sfx_tick();
            }
            if (pressed & (KEY_A | KEY_START)) {
                start_new_match();
            }
            break;

        case ST_INTRO:
            if (--g_state_timer <= 0) {
                if (g_is_player_kick) {
                    g_state = ST_KICK_AIM;
                    g_power = 0;
                    g_power_dir = 1;
                } else {
                    plan_cpu_shot();
                    g_state = ST_SAVE_PREP;
                    g_state_timer = (g_diff == 0) ? 110 : (g_diff == 1 ? 85 : 65);
                }
            }
            break;

        case ST_KICK_AIM: {
            int spd = 2;
            if (keys & KEY_LEFT)  g_aim_x -= spd;
            if (keys & KEY_RIGHT) g_aim_x += spd;
            if (keys & KEY_UP)    g_aim_y -= spd;
            if (keys & KEY_DOWN)  g_aim_y += spd;
            g_aim_x = iclamp(g_aim_x, 46, 194);
            g_aim_y = iclamp(g_aim_y, 30, 84);

            if (pressed & KEY_L) {
                g_curve = iclamp(g_curve - 1, -1, 1);
                sfx_tick();
            }
            if (pressed & KEY_R) {
                g_curve = iclamp(g_curve + 1, -1, 1);
                sfx_tick();
            }
            if (pressed & KEY_B) {
                g_curve = (g_curve == 0) ? 1 : (g_curve == 1 ? -1 : 0);
                sfx_tick();
            }
            if (pressed & KEY_A) {
                g_state = ST_KICK_POWER;
                g_power = 10;
                g_power_dir = 1;
                sfx_lock();
            }
            break;
        }

        case ST_KICK_POWER: {
            int pspd = 2 + g_diff;
            g_power += g_power_dir * pspd;
            if (g_power >= 100) { g_power = 100; g_power_dir = -1; }
            if (g_power <= 0)   { g_power = 0;   g_power_dir = 1;  }

            if (pressed & KEY_B) {
                g_state = ST_KICK_AIM;
                sfx_tick();
            } else if (pressed & KEY_A) {
                g_state = ST_KICK_RUNUP;
                g_state_timer = 18;
                sfx_lock();
            }
            break;
        }

        case ST_KICK_RUNUP:
            g_state_timer--;
            g_str_frame = (g_state_timer & 4) ? 1 : 0;
            if (g_state_timer > 4) g_str_y = 122 - (g_state_timer >> 1);
            if (g_state_timer == 6) pick_cpu_keeper_dive();
            if (g_state_timer <= 0) {
                launch_ball(g_aim_x, g_aim_y, g_curve, g_power);
                g_state = ST_BALL_FLIGHT;
            }
            break;

        case ST_SAVE_PREP: {
            /* Player picks keeper dive zone with D-Pad */
            int lx = (keys & KEY_LEFT) ? -1 : ((keys & KEY_RIGHT) ? 1 : 0);
            int ly = (keys & KEY_UP) ? -1 : ((keys & KEY_DOWN) ? 1 : 0);
            if (lx < 0) g_save_zone_sel = (ly > 0) ? 2 : 1;
            else if (lx > 0) g_save_zone_sel = (ly > 0) ? 4 : 3;
            else if (pressed & (KEY_UP | KEY_DOWN)) g_save_zone_sel = 0;

            g_cue_visible = (g_diff == 0 && g_state_timer < 65) || (g_diff == 1 && g_state_timer < 30);

            if (pressed & (KEY_A | KEY_B) || --g_state_timer <= 0) {
                g_state = ST_SAVE_RUNUP;
                g_state_timer = 20;
                g_cue_visible = (g_diff == 0);
                sfx_lock();
            }
            break;
        }

        case ST_SAVE_RUNUP: {
            /* Allow last-split-second dive tweak right up to strike */
            if (keys & KEY_LEFT)  g_save_zone_sel = (keys & KEY_DOWN) ? 2 : 1;
            else if (keys & KEY_RIGHT) g_save_zone_sel = (keys & KEY_DOWN) ? 4 : 3;

            g_state_timer--;
            g_str_frame = (g_state_timer & 4) ? 1 : 0;
            if (g_state_timer > 4) g_str_y = 122 - (g_state_timer >> 1);
            if (g_state_timer == 2) {
                apply_gk_dive(g_save_zone_sel);
            }
            if (g_state_timer <= 0) {
                launch_ball(g_cpu_shot_x, g_cpu_shot_y, g_cpu_shot_curve, g_cpu_shot_power);
                g_state = ST_BALL_FLIGHT;
            }
            break;
        }

        case ST_BALL_FLIGHT:
            g_bx += g_bvx;
            g_by += g_bvy;
            g_bz += g_bvz;
            if (!g_ball_rebounded) {
                g_bvx += g_bcurve_acc;
            }
            g_bvy -= g_bgrav;
            if (g_by < 0) {
                g_by = 0;
                if (g_bvy < -80) g_bvy = -g_bvy / 3;
                else g_bvy = 0;
            }
            g_ball_angle = (u8)(g_ball_angle + g_ball_spin);

            if (!g_ball_rebounded && (g_bz >> 8) >= 256) {
                resolve_goal_line_collision();
            }
            break;

        case ST_OUTCOME:
            /* Keep ball settling gently inside net or rebounding */
            g_bx += g_bvx;
            g_by += g_bvy;
            g_bz += g_bvz;
            g_bvy -= g_bgrav;
            if (g_ball_in_net) {
                g_bvx = (g_bvx * 7) / 8;
                g_bvz = (g_bvz * 5) / 8;
                if (g_bz > (276 << 8)) g_bz = 276 << 8;
            }
            if (g_by < 0) {
                g_by = 0;
                if (g_bvy < -50) g_bvy = -g_bvy / 3;
                else g_bvy = 0;
                g_bvx = (g_bvx * 7) / 8;
            }
            if (iabs(g_bvx) > 20 || iabs(g_bvz) > 20) {
                g_ball_angle = (u8)(g_ball_angle + g_ball_spin / 2);
            }
            if (--g_state_timer <= 0) {
                advance_turn();
            }
            break;

        case ST_END:
            if (pressed & KEY_A) {
                start_new_match();
            } else if (pressed & KEY_START) {
                reset_positions();
                g_state = ST_TITLE;
                sfx_tick();
            }
            break;
    }

    update_oam_sprites();
    draw_hud();
}

int main(void) {
    /* Initialize Mode 0 with all 4 BGs + 1D OBJ */
    REG_DISPCNT = DCNT_MODE0 | DCNT_OBJ_1D | DCNT_BG0 | DCNT_BG1 | DCNT_BG2 | DCNT_BG3 | DCNT_OBJ;

    REG_BG0CNT = BG_PRIO(0) | BG_CBB(CBB_HUD_GOAL) | BG_SBB(SBB_BG0_HUD)   | BG_4BPP | BG_SIZE_32x32;
    REG_BG1CNT = BG_PRIO(1) | BG_CBB(CBB_HUD_GOAL) | BG_SBB(SBB_BG1_GOAL)  | BG_4BPP | BG_SIZE_32x32;
    REG_BG2CNT = BG_PRIO(2) | BG_CBB(CBB_PITCH)    | BG_SBB(SBB_BG2_PITCH) | BG_4BPP | BG_SIZE_32x32;
    REG_BG3CNT = BG_PRIO(3) | BG_CBB(CBB_STADIUM)  | BG_SBB(SBB_BG3_STAD)  | BG_4BPP | BG_SIZE_32x32;

    /* Translucent blending for ball ground shadow over mowed pitch */
    REG_BLDCNT = BLDCNT_MODE_ALPHA | BLDCNT_DST_BG2 | BLDCNT_DST_BG1 | BLDCNT_DST_BG3;
    REG_BLDALPHA = BLDALPHA(7, 9);

    init_palettes();
    generate_hud_tiles();
    generate_goal_layer();
    generate_stadium_layer();
    generate_pitch_layer();
    generate_obj_sprites();
    build_sky_gradient();
    init_sound();
    reset_positions();
    oam_clear();
    oam_flush();

    for (;;) {
        wait_vblank();
        start_hdma_sky();
        oam_flush();
        update_game();
    }
}
