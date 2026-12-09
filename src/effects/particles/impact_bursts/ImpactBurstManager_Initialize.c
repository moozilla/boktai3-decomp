#include "global.h"
#include "effects/particles/animated_particle.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/video/sprite_pool.h"

static const u16 sImpactBurstResources[] = {0xF62B, 0x31F4};
s32 ImpactBurstManager_Initialize(struct AnimatedParticleManager *manager)
{
    s32 i;
    struct ContactPosition zero;

    gAnimatedParticleManager = manager;
    for (i = 0; i < 2; i++)
        manager->resources[i] = ScriptProc_Start(0x922e, sImpactBurstResources[i]);
    zero.x = 0;
    zero.y = 0;
    zero.z = 0;
    for (i = 0; i < 32; i++) {
        struct AnimatedParticle *particle = &manager->pieces[i];

        particle->active = 0;
        particle->verticalScale = 0;
        particle->direction.x = 0;
        particle->direction.y = 0;
        particle->direction.z = 0;
        if (!AnimData_Load(&particle->resource, 0x4384))
            return -1;
        Sprite_InitUnlinked(&particle->sprite, &particle->resource, 0);
        Anim_SetSequence(&particle->anim, manager->resources[0], 0, 0, 0);
        particle->sprite.priority = 2;
        particle->sprite.position = zero;
    }
    manager->timer = 0;
    return 0;
}
