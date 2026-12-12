#include "engine/math/random.h"
#include "scene/motion/contact_actor_motion.h"
#include "scene/terrain/terrain_sampling.h"

void ContactActor_UpdateRetreat(struct ContactActorPool *pool, struct ContactActor *slot, s32 index)
{
    struct ContactPosition delta;

    if (slot->enter) {
        s32 directionSample;

        slot->enter = 0;
        ContactCollider_SetFlags(&slot->healthCollider, CONTACT_COLLIDER_DISABLED);
        pool->retreatCenter.y = Terrain_SampleHeight(&pool->retreatCenter);
        directionSample = Random_NextSample();
        ContactPosition_SetPolarOffset(&delta, directionSample & 255,
                                       (Random_NextSample() & 127) + 16);
        ContactPosition_AddOffset(&slot->destination, &pool->retreatCenter, &delta);
        slot->targetHeight = (Random_NextSample() & 511) + slot->desiredHeight;
        slot->direction = ContactPosition_DirectionTo(&slot->position, &slot->destination);
        slot->direction += (Random_NextSample() & 15) - 8;
        slot->steeringTimer = (Random_NextSample() & 7) + 8;
        slot->speed = 16;
    }

    if (!slot->steeringTimer) {
        slot->direction = ContactPosition_DirectionTo(&slot->position, &slot->destination);
        slot->direction += (Random_NextSample() & 3) - 1;
        slot->steeringTimer = (Random_NextSample() & 7) + 8;
    } else {
        slot->steeringTimer--;
    }

    ContactPosition_SetPolarOffset(&delta, slot->direction, slot->speed);
    ContactPosition_AddOffset(&slot->position, &slot->position, &delta);
    ContactActor_SetDirectionalSequence(pool, slot, 0);

    if (ContactPosition_DistanceSquaredXZ(&slot->destination, &slot->position) < 128 * 128)
        ContactActor_EnterState(slot, 7);
    else
        slot->stateFrame++;
}
