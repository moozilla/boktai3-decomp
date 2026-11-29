#include "effects/particles/animated_particle.h"
#include "engine/ram.h"
#include "engine/task_manager.h"
void Sprite_Remove(void *);
u32 ImpactBurstManager_Destroy(struct AnimatedParticleManager *manager)
{
    s32 i;

    for (i = 0; i < 32; i++) {
        if (manager->pieces[i].active)
            Sprite_Remove(&manager->pieces[i].sprite);
    }
    Task_SetManager(NULL, &gAnimatedParticleManager);
    return 0;
}
