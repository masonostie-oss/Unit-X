/* if_math.h - Ironfall's math: fx32 20.12 and all its helpers come from ow-core (ow_fx.h, ow_fxmath.h).
   Only FX() lives here. Integer only at run time; FX() is for compile-time constants. */
#ifndef IF_MATH_H
#define IF_MATH_H
#include "ow_fxmath.h"
#define FX_SHIFT 12
#define FX(m)    ((fx32)((m)*FX_ONE))          /* compile-time constants only */
#endif
