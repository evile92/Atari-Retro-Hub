#ifndef GBA_REGS_H
#define GBA_REGS_H

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef signed char        s8;
typedef signed short       s16;
typedef signed int         s32;

#define REG_BASE           0x04000000

#define REG_DISPCNT        (*(volatile u16 *)(REG_BASE + 0x0000))
#define REG_DISPSTAT       (*(volatile u16 *)(REG_BASE + 0x0004))
#define REG_VCOUNT         (*(volatile u16 *)(REG_BASE + 0x0006))

#define REG_BG0CNT         (*(volatile u16 *)(REG_BASE + 0x0008))
#define REG_BG1CNT         (*(volatile u16 *)(REG_BASE + 0x000A))
#define REG_BG2CNT         (*(volatile u16 *)(REG_BASE + 0x000C))
#define REG_BG3CNT         (*(volatile u16 *)(REG_BASE + 0x000E))

#define REG_BG0HOFS        (*(volatile u16 *)(REG_BASE + 0x0010))
#define REG_BG0VOFS        (*(volatile u16 *)(REG_BASE + 0x0012))
#define REG_BG1HOFS        (*(volatile u16 *)(REG_BASE + 0x0014))
#define REG_BG1VOFS        (*(volatile u16 *)(REG_BASE + 0x0016))
#define REG_BG2HOFS        (*(volatile u16 *)(REG_BASE + 0x0018))
#define REG_BG2VOFS        (*(volatile u16 *)(REG_BASE + 0x001A))
#define REG_BG3HOFS        (*(volatile u16 *)(REG_BASE + 0x001C))
#define REG_BG3VOFS        (*(volatile u16 *)(REG_BASE + 0x001E))

/* Color Special Effects (Alpha Blending) */
#define REG_BLDCNT         (*(volatile u16 *)(REG_BASE + 0x0050))
#define REG_BLDALPHA       (*(volatile u16 *)(REG_BASE + 0x0052))

#define BLDCNT_SRC_BG0     (1 << 0)
#define BLDCNT_SRC_BG1     (1 << 1)
#define BLDCNT_SRC_BG2     (1 << 2)
#define BLDCNT_SRC_BG3     (1 << 3)
#define BLDCNT_SRC_OBJ     (1 << 4)
#define BLDCNT_SRC_BD      (1 << 5)
#define BLDCNT_MODE_ALPHA  (1 << 6)
#define BLDCNT_DST_BG0     (1 << 8)
#define BLDCNT_DST_BG1     (1 << 9)
#define BLDCNT_DST_BG2     (1 << 10)
#define BLDCNT_DST_BG3     (1 << 11)
#define BLDCNT_DST_OBJ     (1 << 12)
#define BLDCNT_DST_BD      (1 << 13)

#define BLDALPHA(eva, evb) ((u16)(((eva) & 31) | (((evb) & 31) << 8)))

/* DMA0 (HBlank DMA for scanline sky gradients) */
#define REG_DMA0SAD        (*(volatile u32 *)(REG_BASE + 0x00B0))
#define REG_DMA0DAD        (*(volatile u32 *)(REG_BASE + 0x00B4))
#define REG_DMA0CNT_L      (*(volatile u16 *)(REG_BASE + 0x00B8))
#define REG_DMA0CNT_H      (*(volatile u16 *)(REG_BASE + 0x00BA))

/* ENABLE (0x8000) | START_HBLANK (0x2000) | REPEAT (0x0200) | DST_FIXED (0x0040) | SRC_INC | 16BIT */
#define DMA_HDMA_16        0xA240

/* Display control flags */
#define DCNT_MODE0         0x0000
#define DCNT_OBJ_1D        0x0040
#define DCNT_BG0           0x0100
#define DCNT_BG1           0x0200
#define DCNT_BG2           0x0400
#define DCNT_BG3           0x0800
#define DCNT_OBJ           0x1000

/* BG control helper */
#define BG_PRIO(n)         ((n) & 3)
#define BG_CBB(n)          (((n) & 3) << 2)
#define BG_SBB(n)          (((n) & 31) << 8)
#define BG_4BPP            0x0000
#define BG_SIZE_32x32      (0 << 14)
#define BG_SIZE_64x32      (1 << 14)

/* Memory bases */
#define BG_PALETTE         ((volatile u16 *)0x05000000)
#define OBJ_PALETTE        ((volatile u16 *)0x05000200)
#define VRAM_BASE          ((volatile u16 *)0x06000000)
#define CHARBLOCK_U32(n)   ((volatile u32 *)(0x06000000 + ((n) * 0x4000)))
#define SCREENBLOCK(n)     ((volatile u16 *)(0x06000000 + ((n) * 0x0800)))
#define OBJ_CHARBLOCK_U32  ((volatile u32 *)0x06010000)

/* OAM */
typedef struct {
    u16 attr0;
    u16 attr1;
    u16 attr2;
    s16 fill;
} __attribute__((aligned(4))) OBJ_ATTR;

typedef struct {
    u16 fill0[3];
    s16 pa;
    u16 fill1[3];
    s16 pb;
    u16 fill2[3];
    s16 pc;
    u16 fill3[3];
    s16 pd;
} __attribute__((aligned(4))) OBJ_AFFINE;

#define OAM_MEM            ((volatile OBJ_ATTR *)0x07000000)
#define OAM_AFFINE         ((volatile OBJ_AFFINE *)0x07000000)

#define ATTR0_REG          0x0000
#define ATTR0_AFFINE       0x0100
#define ATTR0_HIDE         0x0200
#define ATTR0_AFFINE_DBL   0x0300
#define ATTR0_4BPP         0x0000
#define ATTR0_BLEND        0x0400
#define ATTR0_SQUARE       0x0000
#define ATTR0_WIDE         0x4000
#define ATTR0_TALL         0x8000
#define ATTR0_Y(y)         ((u16)(y) & 0x00FF)

#define ATTR1_X(x)         ((u16)(x) & 0x01FF)
#define ATTR1_AFFINE_ID(n) (((u16)(n) & 0x1F) << 9)
#define ATTR1_HFLIP        0x1000
#define ATTR1_VFLIP        0x2000
#define ATTR1_SIZE_8       0x0000
#define ATTR1_SIZE_8x8     0x0000
#define ATTR1_SIZE_16x8    0x0000
#define ATTR1_SIZE_16      0x4000
#define ATTR1_SIZE_32      0x8000

#define ATTR2_ID(t)        ((u16)(t) & 0x03FF)
#define ATTR2_PRIO(p)      (((u16)(p) & 3) << 10)
#define ATTR2_PALBANK(b)   (((u16)(b) & 15) << 12)

/* Keypad */
#define REG_KEYINPUT       (*(volatile u16 *)(REG_BASE + 0x0130))
#define KEY_A              (1 << 0)
#define KEY_B              (1 << 1)
#define KEY_SELECT         (1 << 2)
#define KEY_START          (1 << 3)
#define KEY_RIGHT          (1 << 4)
#define KEY_LEFT           (1 << 5)
#define KEY_UP             (1 << 6)
#define KEY_DOWN           (1 << 7)
#define KEY_R              (1 << 8)
#define KEY_L              (1 << 9)

/* Sound (PSG Channels 1, 2 & 4) */
#define REG_SOUND1CNT_L    (*(volatile u16 *)(REG_BASE + 0x0060))
#define REG_SOUND1CNT_H    (*(volatile u16 *)(REG_BASE + 0x0062))
#define REG_SOUND1CNT_X    (*(volatile u16 *)(REG_BASE + 0x0064))
#define REG_SOUND2CNT_L    (*(volatile u16 *)(REG_BASE + 0x0068))
#define REG_SOUND2CNT_H    (*(volatile u16 *)(REG_BASE + 0x006C))
#define REG_SOUND4CNT_L    (*(volatile u16 *)(REG_BASE + 0x0078))
#define REG_SOUND4CNT_H    (*(volatile u16 *)(REG_BASE + 0x007C))
#define REG_SOUNDCNT_L     (*(volatile u16 *)(REG_BASE + 0x0080))
#define REG_SOUNDCNT_H     (*(volatile u16 *)(REG_BASE + 0x0082))
#define REG_SOUNDCNT_X     (*(volatile u16 *)(REG_BASE + 0x0084))

/* 15-bit BGR color helper (0..31 per channel) */
#define RGB15(r, g, b)     ((u16)(((r) & 31) | (((g) & 31) << 5) | (((b) & 31) << 10)))

#define SCREEN_W           240
#define SCREEN_H           160

static inline void wait_vblank(void) {
    while (REG_VCOUNT >= 160) {}
    while (REG_VCOUNT < 160) {}
}

#endif
