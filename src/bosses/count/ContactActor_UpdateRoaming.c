#include "engine/math/random.h"
#include "scene/motion/contact_actor_motion.h"

void ContactActor_UpdateRoaming(struct ContactActorPool *pool, struct ContactActor *slot, s32 index)
{
    struct ContactPosition delta;

    if (slot->enter) {
        slot->enter = 0;
        if (slot->targetIndex >= 0) {
            ContactPosition_SetPolarOffset(&delta, Random_NextSample() & 255, 256);
            ContactPosition_AddOffset(&slot->destination, pool->targets[slot->targetIndex], &delta);
        }
        slot->direction = ContactPosition_DirectionTo(&slot->position, &slot->destination);
        slot->direction += (Random_NextSample() & 63) - 32;
        slot->steeringTimer = (Random_NextSample() & 15) + 16;
        ContactCollider_ClearFlags(&slot->healthCollider, CONTACT_COLLIDER_DISABLED);
    }
    if (pool->clearRequested) {
        ContactActor_EnterState(slot, 6);
        return;
    }

    if (!slot->steeringTimer) {
        if ((Random_NextSample() & 255) < 192) {
            if (slot->targetIndex >= 0) {
                ContactPosition_SetPolarOffset(&delta, Random_NextSample() & 255, 256);
                ContactPosition_AddOffset(&slot->destination, pool->targets[slot->targetIndex],
                                          &delta);
            }
            slot->direction = ContactPosition_DirectionTo(&slot->position, &slot->destination);
            slot->direction += (Random_NextSample() & 63) - 32;
        } else {
            slot->direction = Random_NextSample();
        }
        slot->steeringTimer = (Random_NextSample() & 15) + 16;
    } else {
        slot->steeringTimer--;
    }
    if (slot->targetHeight < slot->desiredHeight)
        slot->targetHeight++;
    else if (slot->targetHeight > slot->desiredHeight)
        slot->targetHeight--;

    ContactPosition_SetPolarOffset(&delta, slot->direction, slot->speed);
    ContactPosition_AddOffset(&slot->position, &slot->position, &delta);
    Collider_SetPosition(&slot->healthCollider, &slot->position, 0);
    ContactActor_SetDirectionalSequence(pool, slot, 0);

    if (ContactPosition_DistanceSquaredXZ(&slot->destination, &slot->position) < 128 * 128) {
        ContactActor_EnterState(slot, 2);
    } else {
        if (slot->retargetTimer) {
            slot->retargetTimer--;
            if (!slot->retargetTimer) {
                if (pool->mode == 2) {
                    if (index <= 7)
                        slot->targetIndex = 1;
                    else
                        slot->targetIndex = 0;
                } else if (pool->mode == 1)
                    slot->targetIndex = 0;
                else
                    slot->targetIndex = -1;
            }
        }
        slot->stateFrame++;
    }
}
