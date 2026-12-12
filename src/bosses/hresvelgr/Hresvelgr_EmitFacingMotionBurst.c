#include "bosses/hresvelgr/motion_entry_layout.h"
#include "engine/math/random.h"
#include "scene/actor/scene_actors.h"
#include "scene/motion/contact_position_motion.h"

void Hresvelgr_EmitFacingMotionBurst(struct StateActor *actor)
{
    struct ContactPosition offset;
    struct ContactPosition targetPosition;
    struct ContactPosition delta;
    s32 i;
    struct ContactPosition *target;

    /* The burst computes a point relative to the player, but the sixteen
     * entries below all start at the actor. */
    ContactPosition_SetPolarOffset(&offset, (actor->bodyDirection + 128) & 255, 768);
    target = actor->playerPositions[0];
    ContactPosition_AddOffset(&targetPosition, &offset, target);

    for (i = 0; i < 16; i++) {
        s32 type;

        ContactPosition_SetPolarOffset(
            &delta, (actor->bodyDirection + (Random_NextSample() >> 3) % 64 - 32) & 255, 128);
        type = Random_NextSample() >> 3;
        type %= 4;
        HresvelgrMotion_CreateWithDelta(&SceneActors_Body(actor)->position, &delta, type,
                                        32 - ((Random_NextSample() >> 3) % 64));
    }
}
