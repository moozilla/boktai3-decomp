#include "player/player.h"
#include "player/player_slot_status.h"
struct Player *SceneActorQuery_FindPlayerInBounds(const struct ContactPosition *center,
                                                  const struct ContactPosition *radius, s32 slot)
{
    struct Player *p = gPlayers[slot];
    if (p && !PlayerSlot_ReadStatus(slot, 8) && Player_ReadStatusBits(&p->statusFlags, 0x4000) &&
        center->x - radius->x <= p->body.position.x &&
        center->x + radius->x >= p->body.position.x &&
        center->z - radius->z <= p->body.position.z && center->z + radius->z >= p->body.position.z)
        return p;
    return 0;
}
