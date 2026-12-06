#include "objects/moving_platforms/named_object.h"
#include "player/player.h"
// For the platform named as the manager follow target: points the player follow target at its contact flags in states 3-4 and clears it otherwise

void MovingPlatform_UpdatePlayerFollowTarget(struct NamedObject *object)
{
    struct NamedObjectManager *manager = gNamedActorManager;
    s32 i;

    for (i = 0; i < 1; i++) {
        struct Player *player = gPlayers[i];

        if (player && object->name == manager->followName) {
            if (object->state == 3 || object->state == 4)
                player->followTarget = &player->movementContactFlags;
            else
                player->followTarget = NULL;
        }
    }
}
