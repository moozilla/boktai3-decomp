#include "global.h"
struct EffectPosition {
    s32 x : 16, y : 16, z : 16, pad : 16;
};
extern const s16 gSineTable[];
void SpriteComponent_SetFramePosition(void *, s32, struct EffectPosition *);
static inline s32 scale(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}
void ActorEffect_SpawnAtAngle(void *actor, struct EffectPosition *origin, s32 angle)
{
    struct EffectPosition position = *origin;
    angle &= 255;
    position.x += scale(170 * gSineTable[(angle + 64) & 255]);
    position.y += 230;
    position.z += scale(170 * gSineTable[angle]);
    SpriteComponent_SetFramePosition(actor, angle, &position);
}
