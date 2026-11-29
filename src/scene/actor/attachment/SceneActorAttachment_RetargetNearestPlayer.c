#include "scene/actor/scene_actor_status.h"
#include "scene/collision/contact_actor.h"
#include "player/player.h"
#include "scene/collision/scene_actor_contact_list.h"
#include "engine/ram.h"
#include "scene/motion/scene_actor_terrain.h"
void SceneActorAttachment_RetargetNearestPlayer(struct ChaseActor *actor,
                                                const struct ContactPosition *origin)
{
    u16 *nearest = NULL;
    s32 bestDistance = 0x7fffffff;
    /* Only the three named halfwords are read. Padding remains unspecified. */
    struct ContactPosition difference;
    s32 count;
    s32 i;

    count = gPlayerCount;
    for (i = 0; i < count; i++) {
        struct Player *player = gPlayers[i];

        if (player) {
            s32 distance;

            SceneActorTerrain_Subtract(&difference, (struct ContactPosition *)&player->position,
                                       origin);
            distance = difference.x * difference.x + difference.z * difference.z;
            if (bestDistance > distance) {
                bestDistance = distance;
                nearest = &gPlayers[i]->positionalEffectGroup;
            }
        }
    }
    if (nearest) {
        u32 mask = ROOM_ACTOR_MOTION_HOLDS_CONTACT;

        if (actor->base.motionFlags & mask) {
            SceneActorContacts_ReleaseNode(actor->group.contactNode);
            actor->base.motionFlags &= ~mask;
            actor->group.contactNode = 0;
        }
        actor->base.tracking.target = nearest;
    }
}
