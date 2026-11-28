#include "global.h"
#include "link/wireless/scene_pool.h"
void Player_GetWorldPosition(s32 i, u32 *d)
{
    if (i <= 1) {
        struct ScenePoolPlayer *player = gParticipantActors[i];
        if (player) {
            d[0] = player->position[0];
            d[1] = player->position[1];
            d[2] = player->position[2];
        }
    }
}
