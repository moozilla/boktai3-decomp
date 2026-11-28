#include "objects/moving_platforms/named_object.h"
#include "player/player.h"

void sub_0810103C(struct NamedObject *object)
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
