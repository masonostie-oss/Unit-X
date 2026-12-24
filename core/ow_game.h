/* ow_game.h - Ironfall Phase 1 simulation core (C99, no floats, no libc I/O) */
#ifndef OW_GAME_H
#define OW_GAME_H
#include "if_math.h"

#define OW_TICK_HZ 30
#define OW_MAX_SOLIDS 32
#define OW_MAX_TARGETS 8
#define OW_MAX_TICKS (OW_TICK_HZ*180)      /* 3 minute run cap */

enum { OW_B_JUMP=1, OW_B_CROUCH=2, OW_B_FIRE=4, OW_B_RESET=8 };
enum { OW_S_WALLRUN=1 };                    /* solid flags: chevron wall-run lanes */

typedef struct { int8_t mx, my; int16_t dyaw, dpitch; uint8_t buttons; } ow_input; /* mx: strafe, my: forward */
typedef struct { fx32 x,y,z; } ow_v3;
typedef struct { ow_v3 min, max; uint8_t flags; } ow_solid;
typedef struct { ow_v3 pos; fx32 radius; uint8_t alive; } ow_target;

typedef struct {
    ow_v3 pos, vel;                 /* pos = feet */
    uint16_t yaw, pitch;            /* pitch: 0 = level, wraps; clamped +-90deg */
    uint8_t on_ground, crouch, sliding, double_used;
    int8_t  wall_nx, wall_nz;       /* normal of wall being run on, 0 if none */
    uint8_t wallrun_ticks;
    uint8_t prev_buttons;
    uint8_t fire_cd;
    fx32 roll;                      /* camera roll while wall-running */
} ow_pilot;

typedef struct {
    ow_pilot p;
    ow_solid solids[OW_MAX_SOLIDS]; int n_solids;
    ow_target targets[OW_MAX_TARGETS]; int n_targets;
    uint32_t tick;
    uint8_t  done;                  /* all targets down */
    uint32_t finish_tick;
    int8_t   last_hit;              /* target index hit this tick, -1 none (for HUD chirp) */
} ow_game;

void   ow_init_gauntlet(ow_game *g);
void   ow_step(ow_game *g, const ow_input *in);
fx32   ow_speed(const ow_game *g);          /* horizontal speed, fx m/s (HUD speedometer) */
uint32_t ow_state_crc(const ow_game *g);

/* ghost: RLE-compressed input stream */
typedef struct { uint8_t *buf; uint32_t len, cap; uint32_t ticks; ow_input last; uint8_t run; } ow_ghost;
void   ow_ghost_begin(ow_ghost *gh, uint8_t *buf, uint32_t cap);
int    ow_ghost_push(ow_ghost *gh, const ow_input *in);   /* 0 ok, -1 full */
int    ow_ghost_end(ow_ghost *gh);                        /* 0 ok, -1 full: the last run of inputs was lost */
/* playback: returns 1 and fills *in while ticks remain */
typedef struct { const uint8_t *buf; uint32_t len, pos; uint8_t left; ow_input cur; } ow_ghost_reader;
void   ow_ghost_read_begin(ow_ghost_reader *r, const uint8_t *buf, uint32_t len);
int    ow_ghost_read(ow_ghost_reader *r, ow_input *out);
/* replays a Gauntlet ghost under this build's rules: its finish time in ticks, or 0 if it doesn't clear the room.
   crc (may be NULL) gets the state CRC where it stopped */
uint32_t ow_ghost_time(const uint8_t *buf, uint32_t len, uint32_t *crc);
#endif
