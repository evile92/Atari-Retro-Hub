#ifndef LEVELS_H
#define LEVELS_H

#include "gba_regs.h"
#include "sprites.h"

#define MAP_W 96
#define MAP_H 20
#define MAX_ENEMIES 12
#define MAX_ITEMS   16
#define FLAG_TILE_X 88

enum {
    ENEMY_NONE = 0,
    ENEMY_LADYBUG = 1,
    ENEMY_BEETLE  = 2,
    ENEMY_BIRD    = 3
};

enum {
    ITEM_NONE        = 0,
    ITEM_STAR        = 1,
    ITEM_GREEN_APPLE = 2,
    ITEM_RED_APPLE   = 3
};

typedef struct {
    u8 type;
    u8 tx;
    u8 ty;
    u8 range_tiles;
} EnemySpawn;

typedef struct {
    u8 type;
    u8 tx;
    u8 ty;
} ItemSpawn;

typedef struct {
    const char *name;
    /* 3-stop HDMA sky gradient */
    u16 sky_top;
    u16 sky_mid;
    u16 sky_bot;
    /* Foreground terrain (Pal 0) */
    u16 grass_hi;
    u16 grass_sh;
    u16 dirt_main;
    u16 dirt_dark;
    u16 dirt_hi;
    /* Wood / Brick / Stone platforms (Pal 1) */
    u16 wood_main;
    u16 wood_dark;
    u16 wood_hi;
    /* Clouds (Pal 5) */
    u16 cloud_hi;
    u16 cloud_sh;
    /* BG2 Midground hills / castle (Pal 4) */
    u16 hill_hi;
    u16 hill_mid;
    u16 hill_dark;
    /* BG3 Distant mountains (Pal 5) */
    u16 mtn_hi;
    u16 mtn_dark;
    /* Level props: bushes, flowers, tufts (Pal 3) */
    u16 prop_hi;
    u16 prop_mid;
    u16 prop_dark;
    u16 flower_col;
    u8  is_night;
    const u8 *ground_gaps;  /* pairs of (start_tx, len) ending with 0,0 */
    const u8 *blocks;       /* triples of (tx, ty, tile_id) ending with 0,0,0 */
    const EnemySpawn *enemies;
    int enemy_count;
    const ItemSpawn *items;
    int item_count;
} LevelDef;

/* Tile helper: write a horizontal span inside a level map */
static inline void fill_rect(u8 map[MAP_H][MAP_W], int x, int y, int w, int h, u8 tile) {
    for (int j = y; j < y + h; j++) {
        if (j < 0 || j >= MAP_H) continue;
        for (int i = x; i < x + w; i++) {
            if (i < 0 || i >= MAP_W) continue;
            map[j][i] = tile;
        }
    }
}

/* ==================== LEVEL 1: GREEN MEADOW ==================== */
static const u8 L1_GAPS[] = {
    24, 2,
    43, 3,
    62, 3,
    0, 0
};
static const u8 L1_BLOCKS[] = {
    /* First ? block: Green Apple */
    12, 13, T_BRICK,
    13, 13, T_QBLOCK,
    14, 13, T_BRICK,
    /* Low bridge & bricks */
    20, 14, T_WOOD,
    21, 14, T_WOOD,
    22, 14, T_WOOD,
    30, 13, T_WOOD,
    31, 13, T_WOOD,
    32, 13, T_WOOD,
    33, 13, T_WOOD,
    /* Mid ? block: Red Apple */
    48, 13, T_BRICK,
    49, 13, T_QBLOCK,
    50, 13, T_BRICK,
    /* Stepping platforms */
    57, 14, T_WOOD,
    58, 14, T_WOOD,
    68, 14, T_WOOD,
    69, 14, T_WOOD,
    70, 14, T_WOOD,
    74, 12, T_WOOD,
    75, 12, T_WOOD,
    76, 12, T_WOOD,
    0, 0, 0
};
static const EnemySpawn L1_ENEMIES[] = {
    {ENEMY_LADYBUG, 18, 15, 5},
    {ENEMY_LADYBUG, 36, 15, 5},
    {ENEMY_BIRD,    46, 10, 8},
    {ENEMY_LADYBUG, 54, 15, 5},
    {ENEMY_BEETLE,  72, 15, 6},
    {ENEMY_BIRD,    79,  9, 6},
};
static const ItemSpawn L1_ITEMS[] = {
    {ITEM_STAR, 9,  14},
    {ITEM_STAR, 10, 13},
    {ITEM_STAR, 21, 12},
    {ITEM_STAR, 31, 11},
    {ITEM_STAR, 32, 11},
    {ITEM_STAR, 44, 12},
    {ITEM_STAR, 57, 12},
    {ITEM_STAR, 69, 12},
    {ITEM_STAR, 75, 10},
    {ITEM_GREEN_APPLE, 13, 11},
    {ITEM_RED_APPLE,   49, 11},
};

/* ==================== LEVEL 2: SUNSET WOODS ==================== */
static const u8 L2_GAPS[] = {
    18, 3,
    33, 3,
    51, 3,
    66, 4,
    0, 0
};
static const u8 L2_BLOCKS[] = {
    10, 13, T_WOOD,
    11, 13, T_QBLOCK,
    12, 13, T_WOOD,
    23, 14, T_WOOD,
    24, 14, T_WOOD,
    25, 14, T_WOOD,
    27, 11, T_WOOD,
    28, 11, T_WOOD,
    29, 11, T_WOOD,
    38, 13, T_BRICK,
    39, 13, T_QBLOCK,
    40, 13, T_BRICK,
    45, 14, T_WOOD,
    46, 14, T_WOOD,
    52, 14, T_WOOD,
    56, 13, T_WOOD,
    57, 13, T_WOOD,
    58, 13, T_WOOD,
    67, 14, T_WOOD,
    68, 14, T_WOOD,
    73, 13, T_BRICK,
    74, 13, T_QBLOCK,
    75, 13, T_BRICK,
    0, 0, 0
};
static const EnemySpawn L2_ENEMIES[] = {
    {ENEMY_LADYBUG, 14, 15, 4},
    {ENEMY_BEETLE,  26, 15, 5},
    {ENEMY_BIRD,    32, 10, 7},
    {ENEMY_LADYBUG, 42, 15, 5},
    {ENEMY_BEETLE,  56, 11, 4},
    {ENEMY_BIRD,    63,  9, 7},
    {ENEMY_BEETLE,  78, 15, 5},
    {ENEMY_BIRD,    82, 10, 5},
};
static const ItemSpawn L2_ITEMS[] = {
    {ITEM_STAR, 14, 14},
    {ITEM_STAR, 24, 12},
    {ITEM_STAR, 28,  9},
    {ITEM_STAR, 34, 12},
    {ITEM_STAR, 45, 12},
    {ITEM_STAR, 57, 11},
    {ITEM_STAR, 67, 12},
    {ITEM_STAR, 77, 14},
    {ITEM_GREEN_APPLE, 11, 11},
    {ITEM_RED_APPLE,   39, 11},
    {ITEM_RED_APPLE,   74, 11},
};

/* ==================== LEVEL 3: STARLIGHT KEEP ==================== */
static const u8 L3_GAPS[] = {
    16, 3,
    29, 3,
    43, 4,
    58, 3,
    71, 4,
    0, 0
};
static const u8 L3_BLOCKS[] = {
    8,  13, T_STONE,
    9,  13, T_QBLOCK,
    10, 13, T_STONE,
    21, 14, T_STONE,
    22, 14, T_STONE,
    23, 14, T_STONE,
    33, 13, T_STONE,
    34, 13, T_QBLOCK,
    35, 13, T_STONE,
    44, 14, T_STONE,
    45, 14, T_STONE,
    49, 12, T_STONE,
    50, 12, T_STONE,
    51, 12, T_STONE,
    59, 14, T_STONE,
    60, 14, T_STONE,
    63, 12, T_STONE,
    64, 12, T_QBLOCK,
    65, 12, T_STONE,
    72, 14, T_STONE,
    73, 14, T_STONE,
    77, 14, T_STONE,
    78, 13, T_STONE,
    79, 12, T_STONE,
    0, 0, 0
};
static const EnemySpawn L3_ENEMIES[] = {
    {ENEMY_BEETLE,  12, 15, 4},
    {ENEMY_BIRD,    20, 10, 6},
    {ENEMY_LADYBUG, 23, 15, 4},
    {ENEMY_BEETLE,  37, 15, 4},
    {ENEMY_BIRD,    46,  9, 7},
    {ENEMY_BEETLE,  53, 15, 4},
    {ENEMY_LADYBUG, 66, 15, 4},
    {ENEMY_BIRD,    70,  9, 6},
    {ENEMY_BEETLE,  81, 15, 5},
    {ENEMY_BIRD,    84, 10, 5},
};
static const ItemSpawn L3_ITEMS[] = {
    {ITEM_STAR, 17, 13},
    {ITEM_STAR, 22, 12},
    {ITEM_STAR, 30, 13},
    {ITEM_STAR, 44, 12},
    {ITEM_STAR, 50, 10},
    {ITEM_STAR, 59, 12},
    {ITEM_STAR, 64,  8},
    {ITEM_STAR, 72, 12},
    {ITEM_STAR, 78, 11},
    {ITEM_GREEN_APPLE, 9,  11},
    {ITEM_RED_APPLE,   34, 11},
    {ITEM_RED_APPLE,   64, 10},
};

static const LevelDef LEVELS[3] = {
    {
        "MEADOW",
        RGB15(6, 17, 30),  /* sky_top: crisp azure */
        RGB15(13, 24, 31), /* sky_mid: bright sky */
        RGB15(24, 29, 31), /* sky_bot: sunlit horizon mist */
        RGB15(10, 27, 9),  /* grass_hi */
        RGB15(3, 16, 5),   /* grass_sh */
        RGB15(18, 11, 5),  /* dirt_main */
        RGB15(12, 7, 3),   /* dirt_dark */
        RGB15(23, 16, 9),  /* dirt_hi */
        RGB15(22, 14, 7),  /* wood_main */
        RGB15(13, 7, 3),   /* wood_dark */
        RGB15(29, 21, 12), /* wood_hi */
        RGB15(31, 31, 31), /* cloud_hi */
        RGB15(22, 27, 31), /* cloud_sh */
        RGB15(8, 22, 12),  /* hill_hi */
        RGB15(5, 16, 9),   /* hill_mid */
        RGB15(3, 11, 7),   /* hill_dark */
        RGB15(15, 22, 27), /* mtn_hi */
        RGB15(10, 16, 23), /* mtn_dark */
        RGB15(9, 26, 9),   /* prop_hi */
        RGB15(5, 19, 6),   /* prop_mid */
        RGB15(3, 12, 4),   /* prop_dark */
        RGB15(31, 14, 18), /* flower_col: meadow pink */
        0,
        L1_GAPS, L1_BLOCKS,
        L1_ENEMIES, (int)(sizeof(L1_ENEMIES) / sizeof(L1_ENEMIES[0])),
        L1_ITEMS,   (int)(sizeof(L1_ITEMS) / sizeof(L1_ITEMS[0]))
    },
    {
        "SUNSET",
        RGB15(15, 7, 16),  /* sky_top: twilight violet */
        RGB15(29, 13, 7),  /* sky_mid: fiery orange */
        RGB15(31, 23, 10), /* sky_bot: golden amber glow */
        RGB15(20, 22, 6),  /* grass_hi */
        RGB15(11, 13, 3),  /* grass_sh */
        RGB15(16, 9, 5),   /* dirt_main */
        RGB15(10, 5, 3),   /* dirt_dark */
        RGB15(22, 14, 8),  /* dirt_hi */
        RGB15(21, 12, 5),  /* wood_main */
        RGB15(12, 6, 2),   /* wood_dark */
        RGB15(29, 19, 9),  /* wood_hi */
        RGB15(31, 26, 18), /* cloud_hi */
        RGB15(23, 12, 11), /* cloud_sh */
        RGB15(15, 12, 7),  /* hill_hi */
        RGB15(11, 7, 6),   /* hill_mid */
        RGB15(7, 4, 5),    /* hill_dark */
        RGB15(19, 10, 12), /* mtn_hi */
        RGB15(12, 6, 10),  /* mtn_dark */
        RGB15(23, 18, 5),  /* prop_hi: autumn gold */
        RGB15(16, 11, 4),  /* prop_mid */
        RGB15(9, 6, 3),    /* prop_dark */
        RGB15(31, 21, 6),  /* flower_col: marigold */
        0,
        L2_GAPS, L2_BLOCKS,
        L2_ENEMIES, (int)(sizeof(L2_ENEMIES) / sizeof(L2_ENEMIES[0])),
        L2_ITEMS,   (int)(sizeof(L2_ITEMS) / sizeof(L2_ITEMS[0]))
    },
    {
        "NIGHT",
        RGB15(1, 2, 7),    /* sky_top: midnight indigo */
        RGB15(3, 5, 13),   /* sky_mid: royal night */
        RGB15(7, 9, 19),   /* sky_bot: moonlit horizon */
        RGB15(12, 16, 24), /* grass_hi (stone highlight) */
        RGB15(5, 8, 13),   /* grass_sh */
        RGB15(8, 9, 14),   /* dirt_main */
        RGB15(4, 4, 8),    /* dirt_dark */
        RGB15(13, 15, 21), /* dirt_hi */
        RGB15(13, 14, 21), /* wood_main (castle stone) */
        RGB15(7, 8, 12),   /* wood_dark */
        RGB15(21, 23, 29), /* wood_hi */
        RGB15(16, 18, 25), /* cloud_hi */
        RGB15(8, 10, 16),  /* cloud_sh */
        RGB15(7, 9, 15),   /* hill_hi (castle silhouette) */
        RGB15(5, 6, 11),   /* hill_mid */
        RGB15(2, 3, 7),    /* hill_dark */
        RGB15(9, 12, 21),  /* mtn_hi */
        RGB15(4, 6, 13),   /* mtn_dark */
        RGB15(10, 13, 20), /* prop_hi */
        RGB15(6, 8, 14),   /* prop_mid */
        RGB15(3, 4, 9),    /* prop_dark */
        RGB15(20, 26, 31), /* flower_col: pale frost */
        1,
        L3_GAPS, L3_BLOCKS,
        L3_ENEMIES, (int)(sizeof(L3_ENEMIES) / sizeof(L3_ENEMIES[0])),
        L3_ITEMS,   (int)(sizeof(L3_ITEMS) / sizeof(L3_ITEMS[0]))
    }
};

static inline int is_solid_tile(u8 t) {
    return (t == T_GRASS_TOP || t == T_GRASS_L || t == T_GRASS_R ||
            t == T_DIRT || t == T_DIRT_DEEP || t == T_DIRT_L || t == T_DIRT_R ||
            t == T_BRICK || t == T_QBLOCK || t == T_QUSED ||
            t == T_WOOD || t == T_STONE || t == T_STONE_TOP);
}

static void build_level_map(int lvl_idx, u8 map[MAP_H][MAP_W]) {
    const LevelDef *lv = &LEVELS[lvl_idx];
    for (int y = 0; y < MAP_H; y++) {
        for (int x = 0; x < MAP_W; x++) {
            map[y][x] = T_EMPTY;
        }
    }

    u8 top_tile  = (lvl_idx == 2) ? T_STONE_TOP : T_GRASS_TOP;
    u8 sub_tile  = (lvl_idx == 2) ? T_STONE     : T_DIRT;
    u8 deep_tile = (lvl_idx == 2) ? T_STONE     : T_DIRT_DEEP;

    /* Solid base floor rows 17..19 */
    fill_rect(map, 0, 17, MAP_W, 1, top_tile);
    fill_rect(map, 0, 18, MAP_W, 1, sub_tile);
    fill_rect(map, 0, 19, MAP_W, 1, deep_tile);

    /* Cut gaps */
    for (int i = 0; lv->ground_gaps[i + 1] != 0; i += 2) {
        fill_rect(map, lv->ground_gaps[i], 17, lv->ground_gaps[i + 1], 3, T_EMPTY);
    }

    /* Solid landing pedestal under flag */
    fill_rect(map, FLAG_TILE_X - 2, 17, 10, 1, top_tile);
    fill_rect(map, FLAG_TILE_X - 2, 18, 10, 1, sub_tile);
    fill_rect(map, FLAG_TILE_X - 2, 19, 10, 1, deep_tile);

    /* Round cliff edges next to gaps for Meadow & Sunset */
    if (lvl_idx != 2) {
        for (int x = 1; x < MAP_W - 1; x++) {
            if (map[17][x] == T_GRASS_TOP) {
                if (map[17][x - 1] == T_EMPTY) {
                    map[17][x] = T_GRASS_L;
                    map[18][x] = T_DIRT_L;
                    map[19][x] = T_DIRT_L;
                } else if (map[17][x + 1] == T_EMPTY) {
                    map[17][x] = T_GRASS_R;
                    map[18][x] = T_DIRT_R;
                    map[19][x] = T_DIRT_R;
                }
            }
        }
    }

    /* Place floating platforms & ? blocks */
    for (int i = 0; lv->blocks[i + 2] != 0; i += 3) {
        int bx = lv->blocks[i];
        int by = lv->blocks[i + 1];
        u8 bt  = lv->blocks[i + 2];
        if (bx >= 0 && bx < MAP_W && by >= 0 && by < MAP_H) {
            map[by][bx] = bt;
        }
    }

    /* Scatter pass-through background props on row 16 */
    for (int x = 5; x < FLAG_TILE_X - 2; x++) {
        if (map[16][x] != T_EMPTY) continue;
        if (!is_solid_tile(map[17][x])) continue;
        /* Keep props clear of cliff edge tiles */
        if (map[17][x] == T_GRASS_L || map[17][x] == T_GRASS_R) continue;

        int pat = x & 15;
        if (lvl_idx == 0) {
            /* Meadow: lush bushes, wildflowers, grass tufts */
            if (pat == 1 && is_solid_tile(map[17][x + 1]) && is_solid_tile(map[17][x + 2]) &&
                map[17][x + 1] != T_GRASS_R && map[17][x + 2] != T_GRASS_R &&
                map[16][x + 1] == T_EMPTY && map[16][x + 2] == T_EMPTY) {
                map[16][x]     = T_BUSH_L;
                map[16][x + 1] = T_BUSH_M;
                map[16][x + 2] = T_BUSH_R;
            } else if (pat == 6) {
                map[16][x] = T_FLOWER_1;
            } else if (pat == 9) {
                map[16][x] = T_TUFT;
            } else if (pat == 12) {
                map[16][x] = T_FLOWER_2;
            }
        } else if (lvl_idx == 1) {
            /* Sunset: autumn bushes, wooden fences, tufts */
            if (pat == 2 && is_solid_tile(map[17][x + 1]) && map[16][x + 1] == T_EMPTY &&
                map[17][x + 1] != T_GRASS_R) {
                map[16][x]     = T_FENCE;
                map[16][x + 1] = T_FENCE;
            } else if (pat == 7 && is_solid_tile(map[17][x + 1]) && is_solid_tile(map[17][x + 2]) &&
                       map[17][x + 1] != T_GRASS_R && map[17][x + 2] != T_GRASS_R &&
                       map[16][x + 1] == T_EMPTY && map[16][x + 2] == T_EMPTY) {
                map[16][x]     = T_BUSH_L;
                map[16][x + 1] = T_BUSH_M;
                map[16][x + 2] = T_BUSH_R;
            } else if (pat == 13) {
                map[16][x] = T_TUFT;
            }
        } else {
            /* Night: flickering wall torches & tufts */
            if (pat == 3 || pat == 11) {
                map[16][x] = T_TORCH;
            } else if (pat == 7) {
                map[16][x] = T_TUFT;
            }
        }
    }

    /* Finish flagpole at x = FLAG_TILE_X */
    map[11][FLAG_TILE_X] = T_FLAG_TOP;
    for (int y = 12; y <= 16; y++) {
        map[y][FLAG_TILE_X] = T_FLAG_POLE;
    }
}

#endif
