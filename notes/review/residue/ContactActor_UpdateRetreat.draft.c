/* Plain draft of ContactActor_UpdateRetreat (lint-errors lane, 2026-12-09): 125/120 differing.
   nextRandomFrom without its do/while: `*cursor = (*cursor + 1) & 1023; return table[*cursor];`. */
void ContactActor_UpdateRetreat(struct ContactActorPool *pool, struct ContactActor *slot, s32 index)
{
    struct ContactPosition delta;
    s32 dx, dz;

    if (slot->enter) {
        u32 angle, radius;
        slot->enter = 0;
        ContactCollider_SetFlags(&slot->healthCollider, 4);
        pool->retreatCenter.y = Terrain_SampleHeight(&pool->retreatCenter);
        angle = nextRandomFrom(gRandomTable, &gRandomIndex) & 255;
        radius = (nextRandomFrom(gRandomTable, &gRandomIndex) & 127) + 16;
        SceneActor_SetChargeOffset(angle, &delta, radius);
        addPosition(&slot->destination, &delta, &pool->retreatCenter);
        slot->targetHeight = (SceneActorEffects_NextSample(gRandomTable) & 511) + slot->desiredHeight;
        slot->direction = Math_Atan2(slot->destination.x - slot->position.x,
                                     slot->destination.z - slot->position.z);
        slot->direction += (SceneActorEffects_NextSample(gRandomTable) & 15) - 8;
        slot->steeringTimer = (SceneActorEffects_NextSample(gRandomTable) & 7) + 8;
        slot->speed = 16;
    }
    if (!slot->steeringTimer) {
        slot->direction = Math_Atan2(slot->destination.x - slot->position.x,
                                     slot->destination.z - slot->position.z);
        slot->direction += (SceneActorEffects_NextSample(gRandomTable) & 3) - 1;
        slot->steeringTimer = (SceneActorEffects_NextSample(gRandomTable) & 7) + 8;
    } else {
        slot->steeringTimer--;
    }
    SceneActor_SetChargeOffset(slot->direction, &delta, slot->speed);
    slot->position.x += delta.x;
    slot->position.y += delta.y;
    slot->position.z += delta.z;
    ContactActor_SetDirectionalSequence(pool, slot, 0);
    dx = slot->destination.x - slot->position.x;
    dz = slot->destination.z - slot->position.z;
    if (dx * dx + dz * dz <= 16383)
        ContactActor_EnterState(slot, 7);
    else
        slot->stateFrame++;
}
