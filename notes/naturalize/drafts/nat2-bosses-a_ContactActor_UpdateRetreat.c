static inline u32 headingTo(const struct ContactPosition *from, const struct ContactPosition *to)
{
    return Math_Atan2(to->x - from->x, to->z - from->z);
}

static inline s32 planarDistanceSq(const struct ContactPosition *from,
                                   const struct ContactPosition *to)
{
    s32 dx = to->x - from->x;
    s32 dz = to->z - from->z;
    return dx * dx + dz * dz;
}

static inline void velocityOf(struct ContactPosition *out, u32 direction, u32 speed)
{
    out->x = SceneActor_ChargeComponent(gUnk_086149C4[(direction + 64) & 255] * speed);
    out->y = 0;
    out->z = SceneActor_ChargeComponent(gUnk_086149C4[direction] * speed);
}

static inline void moveBy(struct ContactPosition *position, const struct ContactPosition *delta)
{
    position->x += delta->x;
    position->y += delta->y;
    position->z += delta->z;
}

void ContactActor_UpdateRetreat(struct ContactActorPool *pool, struct ContactActor *slot, s32 index)
{
    struct ContactPosition delta;
    s32 turn;

    if (slot->enter) {
        u32 origin;
        u32 angle;
        u32 radius;

        slot->enter = 0;
        ContactCollider_SetFlags(&slot->healthCollider, 4);
        pool->retreatCenter.y = Terrain_SampleHeight(&pool->retreatCenter);
        PARTICLE_RANDOM_CAPTURE_ORIGIN(origin);
        angle = SceneActorEffects_NextSample(gRandomTable) & 255;
        radius = (SceneActorEffects_NextSample(gRandomTable) & 127) + 16;
        velocityOf(&delta, angle, radius);
        addPosition(&slot->destination, &delta, &pool->retreatCenter);
        slot->targetHeight = (SceneActorEffects_NextSample(gRandomTable) & 511) + slot->desiredHeight;
        slot->direction = headingTo(&slot->position, &slot->destination);
        turn = (SceneActorEffects_NextSample(gRandomTable) & 15) - 8;
        slot->direction += turn;
        slot->steeringTimer = (SceneActorEffects_NextSample(gRandomTable) & 7) + 8;
        slot->speed = 16;
    }
    if (slot->steeringTimer == 0) {
        slot->direction = headingTo(&slot->position, &slot->destination);
        turn = (SceneActorEffects_NextSample(gRandomTable) & 3) - 1;
        slot->direction += turn;
        slot->steeringTimer = (SceneActorEffects_NextSample(gRandomTable) & 7) + 8;
    } else {
        slot->steeringTimer--;
    }
    velocityOf(&delta, slot->direction, slot->speed);
    moveBy(&slot->position, &delta);
    ContactActor_SetDirectionalSequence(pool, slot, 0);
    if (planarDistanceSq(&slot->position, &slot->destination) < 0x4000)
        ContactActor_EnterState(slot, 7);
    else
        slot->stateFrame++;
}
