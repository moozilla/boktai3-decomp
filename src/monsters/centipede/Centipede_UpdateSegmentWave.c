#include "global.h"
#include "scene/actor/scene_actor_reset.h"
#include "engine/math/movement_curve.h"
#include "monsters/centipede/centipede_body.h"
extern s16 gSineTable[];
static inline s32 Tentacle_TruncateFixed12(s32 value)
{
    if (value >= 0)
        return value >> 12;
    return -((-value) >> 12);
}
static inline u8 Tentacle_TestWaveFlags(u8 *flags, u32 mask)
{
    if (*flags & mask)
        return 1;
    return 0;
}

void Centipede_UpdateSegmentWave(struct ChaseActor *actor)
{
    struct TentacleBody *trail = actor->base.context;
    struct ContactPosition output, previous;
    s32 sign, i;
    {
        struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
        drawable->sprite.position.x += Tentacle_TruncateFixed12(gSineTable[(trail->wavePhase + 64) & 255] * 2);
    }
    {
        struct SceneActorAnimationSequenceDrawable *drawable = actor->base.drawable;
        drawable->sprite.position.z += Tentacle_TruncateFixed12(gSineTable[trail->wavePhase] * 16);
    }
    trail->wavePhase += 8;
    sign = 1;
    for (i = 1; i < trail->segmentCount - 1; i += 2) {
        trail->segments[i].sprite.position.x +=
            sign * Tentacle_TruncateFixed12(gSineTable[trail->segments[i].wavePhase] * 4);
        trail->segments[i].wavePhase += 8;
        sign = -sign;
    }
    previous = ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.position;
    for (i = 0; i < trail->segmentCount - 1; i += 2) {
        MovementCurve_InterpolatePosition(&output, &previous, &trail->segments[i + 1].sprite.position, 1,
                                          512, 0, 0);
        trail->segments[i].sprite.position = output;
        previous = trail->segments[i + 1].sprite.position;
    }
}

void Centipede_ClearAlternateTrailFollowers(struct ChaseActor *actor)
{
    struct TentacleBody *trail = actor->base.context;
    s32 live = 0;
    s32 i;
    for (i = 0; i < trail->segmentCount; i++) {
        if (!Tentacle_TestWaveFlags(&trail->segments[i].animation.status, TENTACLE_SEGMENT_REMOVED)) {
            if (live == 1)
                live = 0;
            else {
                trail->segments[i].animation.status = (s8)trail->segments[i].animation.status & ~TENTACLE_SEGMENT_FOLLOWS_TRAIL;
                live++;
            }
        }
    }
}
