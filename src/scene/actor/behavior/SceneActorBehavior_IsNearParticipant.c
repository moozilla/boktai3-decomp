#include "scene/collision/scene_actor_contact_list.h"
#include "player/player.h"
#include "engine/ram.h"
struct SceneActorBehaviorContactObject {
    u8 unknown0[12];
    struct ContactPosition position;
};
u8 SceneActorBehavior_IsNearParticipant(struct ChaseActor *actor)
{
    struct ContactPackedVector difference;
    s32 i;
    struct Player *player;
    struct SceneActorContactNode *node;
    for (i = 0; i <= gPlayerCount; i++) {
        player = gPlayers[i];
        if (player) {
            difference.x = actor->base.body.position.x - player->body.position.x;
            if (abs(difference.x) <= 255) {
                difference.z = actor->base.body.position.z - player->body.position.z;
                if (abs(difference.z) <= 255)
                    return 1;
            }
        }
    }
    node = SceneActorContacts_FindNodeByKind(4);
    if (node) {
        difference.x = actor->base.body.position.x -
                       ((struct SceneActorBehaviorContactObject *)node->object)->position.x;
        if (abs(difference.x) <= 255) {
            difference.z = actor->base.body.position.z -
                           ((struct SceneActorBehaviorContactObject *)node->object)->position.z;
            if (abs(difference.z) <= 255)
                return 1;
        }
    }
    return 0;
}
