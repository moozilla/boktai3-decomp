#include "scene/actor/scene_actor_placement.h"
#include "engine/math/monster_particle_random.h"
#include "scene/collision/packed_contact_vector.h"

struct SceneActorEmissionPhase {
    u8 unknown0[0x2BA];
    u8 amplitude;
    s8 amplitudeStep;
};

s32 ImpactParticleGroup_SpawnRadial(s32, s32, void *, u32, s32, s32, s32, s32, s32, s32, s32);

static inline s32 NextBurstCount(void)
{
    return (ParticleRandom_ReadSample(gRandomTable) & 3) + 1;
}

/* Three particle bursts around the actor, raised by offset->y. */
static inline void EmitBurst(struct RoomActor *actor, const struct PackedContactVector *offset,
                             s32 kind, u32 angle)
{
    struct PackedContactVector position;
    struct PackedContactVector jitter;

    /* confidence=low: a jitter that is drawn but never applied. */
    jitter.y = ParticleRandom_ReadDirectSample(gRandomTable);
    jitter.z = ParticleRandom_ReadDirectSample(gRandomTable);
    position = *(struct PackedContactVector *)&actor->body.position;
    position.y += offset->y;
    {
        s32 count = NextBurstCount() + 1;
        s32 duration = (ParticleRandom_ReadDirectSample(gRandomTable) & 3) + 6;
        ImpactParticleGroup_SpawnRadial(count, kind, &position, angle, 8, duration, 4, 10, 8, 5,
                                        10);
    }
    {
        u32 direction = (angle + (ParticleRandom_ReadDirectSample(gRandomTable) & 7)) & 255;
        s32 duration = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) + 6;
        ImpactParticleGroup_SpawnRadial(3, kind, &position, direction, 8, duration, 4, 14, 4, 6,
                                        10);
    }
    {
        u32 direction = (angle + (ParticleRandom_ReadDirectSample(gRandomTable) & 15)) & 255;
        s32 count = NextBurstCount();
        s32 duration = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) + 4;
        ImpactParticleGroup_SpawnRadial(count, kind, &position, direction, 8, duration, 2, 6, 3, 5,
                                        10);
    }
}

void SceneActorPlacement_EmitTimedParticles(struct RoomActor *actor)
{
    struct SceneActorEmissionPhase *phase = (void *)actor;
    u32 angle;
    struct PackedContactVector offset;

    if (!actor->defeatTimer)
        return;
    --actor->defeatTimer;
    angle = ((actor->reactionDirection + 9) & 7) << 5;
    angle += phase->amplitude;
    phase->amplitude += phase->amplitudeStep * 4;
    if (phase->amplitude > 64) {
        s32 step;
        phase->amplitude = 64;
        step = phase->amplitudeStep;
        phase->amplitudeStep = -step;
    }
    if (Mod(actor->defeatTimer, 4))
        return;
    Memory_Clear(&offset, 8);
    switch (actor->category) {
        case 2:
            offset.y = 0;
            if (!actor->paletteOffset)
                EmitBurst(actor, &offset, 9, angle);
            else
                EmitBurst(actor, &offset, 10, angle);
            break;
        case 14:
            offset.y = 40;
            EmitBurst(actor, &offset, 11, angle);
            break;
    }
}
