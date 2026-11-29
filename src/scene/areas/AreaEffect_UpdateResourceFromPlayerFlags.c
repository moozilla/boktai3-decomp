#include "scene/areas/area_effect.h"
void AreaEffect_UpdateResourceFromPlayerFlags(struct AreaEffectManager *manager)
{
    struct Player *player = manager->player;
    u32 mask = 32;
    u32 mode;
    if (player->statusFlags & mask) {
        mode = 2;
    } else if (player->statusFlags & 16) {
        mode = 1;
    } else {
        mode = 0;
    }
    AreaEffect_AccumulatePlayerResource(manager, mode);
}
