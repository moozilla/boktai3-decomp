#include "bosses/hresvelgr/hresvelgr_motion.h"
#include "scene/actor/scene_actors.h"

void Hresvelgr_EmitFacingMotion(struct HresvelgrTravelActor *actor)
{
    struct StateActor *state = (struct StateActor *)actor;
    struct ContactPosition position;
    struct ContactPosition velocity;
    s32 flipSample = Random_NextSample();

    /* Pick either side of the line of travel. */
    ContactPosition_SetPolarOffset(&position,
                                   ((flipSample >> 3) % 2) * 128 + (actor->side + 1) * 64,
                                   (Random_NextSample() >> 3) % 1024);
    ContactPosition_AddOffset(&position, &position, &SceneActors_Body(state)->position);
    ContactPosition_SetPolarOffset(&velocity, actor->side * 64, 128);
    HresvelgrMotion_CreateWithDelta(&position, &velocity, (Random_NextSample() >> 3) % 4, 32);
}

static inline void SubtractPositions(struct ContactPosition *out, const struct ContactPosition *a,
                                     const struct ContactPosition *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

void Hresvelgr_SetPartApproachMotion(struct StateActor *actor, s32 radius, s32 speed,
                                     u32 playerIndex)
{
    struct ContactPosition offset;
    const struct ContactPosition *target;

    ContactPosition_SetPolarOffset(&offset, ((actor->animationFacing4 >> 1) << 6) + 128, radius);
    target = actor->playerPositions[playerIndex];
    ContactPosition_AddOffset(&offset, &offset, target);
    SubtractPositions(&SceneActors_Body(actor)->motion, &offset,
                      &SceneActors_Body(actor)->position);
    Hresvelgr_SetSpeed(&SceneActors_Body(actor)->motion, speed);
}
