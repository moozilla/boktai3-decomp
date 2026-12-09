#include "global.h"

struct NidhoggrDistanceEffect {
    void *update;
    void *destroy;
    u8 pad8[0x2c];
    u16 frame;
    u8 pad36[0xa];
    s16 x;
    u8 pad42[0x136];
    s16 speed;
    u8 pad17A[6];
    u8 phase, phaseTimer;
    s16 startX;
};
static const u8 sNidhoggrDistanceEffectPhaseFrames[] = {0, 3, 6, 9, 0xC, 0xF};

static const u8 sNidhoggrDistanceEffectPhaseDurations[] = {0x1, 0x1,  0x2, 0x3, 0x4,
                                                           0x6, 0x1E, 0x0, 0x0, 0x0};
s32 Callback_InvokeActor(void *, void *);
static inline void Nidhoggr_EndDistanceEffect(struct NidhoggrDistanceEffect *effect)
{
    effect->update = 0;
    if (effect->destroy) {
        Callback_InvokeActor(effect, effect->destroy);
        effect->destroy = 0;
    }
}

void Nidhoggr_UpdateDistanceLimitedEffect(struct NidhoggrDistanceEffect *effect)
{
    if (effect->x - effect->startX > 0x1000) {
        Nidhoggr_EndDistanceEffect(effect);
        return;
    }
    if (effect->phase > 5 && effect->speed > 8)
        effect->speed--;
    if (effect->phaseTimer < sNidhoggrDistanceEffectPhaseDurations[effect->phase])
        return;
    if (effect->phase > 5) {
        Nidhoggr_EndDistanceEffect(effect);
        return;
    }
    effect->phase++;
    if (effect->phase <= 5)
        effect->frame = sNidhoggrDistanceEffectPhaseFrames[effect->phase];
    effect->phaseTimer = 0;
}
