/* if_best.h - the best Gauntlet run on disk: best.orp, an ow-core replay file (ow_replay.h).
     header, 16 bytes: "IFGH" | version u32 = 1 | room u32 = 0 (the Gauntlet) | finish time in ticks u32
     frames, 7 bytes:  mx i8 | my i8 | dyaw i16 | dpitch i16 | buttons u8, one per tick
     end digest:       ow_state_crc at the finish, to compare a PC run with a DSi one
   A run is only kept if replaying it clears the room under the movement rules in this build, so a ghost from
   before a movement change is left out instead of running into walls. */
#ifndef IF_BEST_H
#define IF_BEST_H
#include "ow_game.h"

typedef struct {
    uint8_t  data[OW_MAX_TICKS*8];  /* the inputs, RLE as in ow_ghost */
    uint32_t len;
    uint32_t ticks;                 /* finish time; 0 = no best run yet */
} IfBest;

/* takes a finished recording as the best run; 0 = it doesn't clear the room (or was cut short), b unchanged */
int if_best_set(IfBest *b, const uint8_t *data, uint32_t len);
/* writes a .tmp file, then renames it over path; 1 = on disk */
int if_best_save(const IfBest *b, const char *path);
/* reads path. With no file there, reads old_path (best.owg, the bare RLE stream builds before Dec 24, 2026
   wrote) and saves it to path if it still clears the room. old_path is never changed. 1 = b holds a run */
int if_best_load(IfBest *b, const char *path, const char *old_path);
#endif
