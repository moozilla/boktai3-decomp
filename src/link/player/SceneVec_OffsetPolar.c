#include "global.h"
#include "engine/math/scene_vec.h"
extern s16 gSineTable[];

static inline s32 scale(s32 product)
{
    return product >= 0 ? product >> 12 : -((-product) >> 12);
}

void SceneVec_OffsetPolar(struct ContactPosition *out, const struct ContactPosition *in, s32 angle,
                          s32 distance)
{
    out->x = in->x + scale(gSineTable[(angle + 64) & 255] * distance);
    out->y = in->y;
    out->z = in->z + scale(gSineTable[angle & 255] * distance);
}
