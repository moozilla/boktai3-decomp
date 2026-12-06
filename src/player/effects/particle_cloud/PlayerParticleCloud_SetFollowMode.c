#include "global.h"
#include "engine/ram.h"
#include "player/effects/player_particle_cloud.h"
// Sets mode 2 where the anchor follows the player depending on its status flag; empty 40-step loop kept

s32 PlayerParticleCloud_SetFollowMode(void)
{
    struct CloudTask *task = gCloudTask;
    s32 i;

    if (task == NULL)
        return -1;
    task->mode = 2;
    for (i = 0; i < 40; i++)
        ;
    return 0;
}
