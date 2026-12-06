#include "global.h"
#include "engine/ram.h"
#include "player/effects/player_particle_cloud.h"
// Sets mode 3 (anchor above the player head) and switches every particle to behavior kind 2; mode meaning tentative

s32 PlayerParticleCloud_SetOverheadMode(void)
{
    struct CloudTask *task = gCloudTask;
    struct CloudParticle *particle;
    s32 i;

    if (task == NULL)
        return -1;
    task->mode = 3;
    particle = task->particles;
    for (i = 0; i < 40; i++, particle++)
        particle->kind = 2;
    return 0;
}
