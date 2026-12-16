/* ow_fx.h - 20.12 fixed point, integer-only, deterministic on DSi (ARM9) and PC */
#ifndef OW_FX_H
#define OW_FX_H
#include <stdint.h>
typedef int32_t fx32;
#define FX_SHIFT 12
#define FX_ONE   (1<<FX_SHIFT)
#define FX(m)    ((fx32)((m)*FX_ONE))          /* compile-time constants only */
static inline fx32 fx_mul(fx32 a, fx32 b){ return (fx32)(((int64_t)a*b)>>FX_SHIFT); }
static inline fx32 fx_div(fx32 a, fx32 b){ return (fx32)(((int64_t)a<<FX_SHIFT)/b); }
static inline fx32 fx_abs(fx32 a){ return a<0?-a:a; }
static inline fx32 fx_min(fx32 a, fx32 b){ return a<b?a:b; }
static inline fx32 fx_max(fx32 a, fx32 b){ return a>b?a:b; }
static inline fx32 fx_clamp(fx32 v, fx32 lo, fx32 hi){ return v<lo?lo:(v>hi?hi:v); }
/* angles: 0..1023 = full turn (stored as 16-bit, top 10 bits used for table) */
extern const fx32 ow_sintab[1024];
static inline fx32 fx_sin(uint16_t a){ return ow_sintab[(a>>6)&1023]; }
static inline fx32 fx_cos(uint16_t a){ return ow_sintab[((a>>6)+256)&1023]; }
uint32_t fx_isqrt64(uint64_t v);
#endif
