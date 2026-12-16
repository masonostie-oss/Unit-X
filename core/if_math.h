/* if_math.h - Ironfall's math on top of ow-core: fx32 20.12, fx_mul/fx_div/fx_sin/fx_cos come from ow-core's ow_fx.h.
   Only game-side helpers live here. Integer only at run time; FX() is for compile-time constants. */
#ifndef IF_MATH_H
#define IF_MATH_H
#include "ow_fx.h"
#define FX_SHIFT 12
#define FX(m)    ((fx32)((m)*FX_ONE))          /* compile-time constants only */
static inline fx32 fx_abs(fx32 a){ return a<0?-a:a; }
static inline fx32 fx_min(fx32 a, fx32 b){ return a<b?a:b; }
static inline fx32 fx_max(fx32 a, fx32 b){ return a>b?a:b; }
static inline fx32 fx_clamp(fx32 v, fx32 lo, fx32 hi){ return v<lo?lo:(v>hi?hi:v); }
uint32_t fx_isqrt64(uint64_t v);
#endif
