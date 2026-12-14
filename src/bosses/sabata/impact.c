#include "bosses/sabata/sabata.h"
#include "scene/collision/contact_actor.h"
#include "engine/engine.h"
#include "engine/ram.h"

s32 Math_Atan2(s32, s32);

static inline u32 TestColliderFlags(struct ContactCollider *source, u32 mask)
{
    return source->flags & mask;
}

void SabataImpact_OnProximityContact(struct ContactCollider *source, struct ContactCollider *target,
                                    struct Sabata *sabata)
{
    s32 delta = sabata->base.playerBearings[0] - sabata->base.body.direction;
    s32 distance;
    u32 reward;
    if (delta > 128)
        delta -= 256;
    else if (delta < -128)
        delta += 256;
    if (delta < 0)
        delta = -delta;
    distance = delta;
    if (TestColliderFlags(source, 0x100))
        sabata->hitDirection = source->direction;
    else
        sabata->hitDirection = Math_Atan2(target->x - source->x, target->z - source->z);
    if (distance <= 32)
        sabata->frontalContact = 1;
    reward = source->statRewardFlags;
    sabata->proximityRewardFlags = reward;
}

void Collision_CalculateDamageResponse(struct ContactCollider *, struct ContactCollider *);

void PlayerStats_AddContactHundredths(struct ContactCollider *, struct ContactCollider *, s32);

void SabataImpact_OnBodyHit(struct ContactCollider *attack, struct ContactCollider *defense,
                              struct Sabata *sabata)
{
    struct Sabata *boss = sabata;
    u32 rewardMask;
    u32 attributes;
    Collision_CalculateDamageResponse(attack, defense);
    sabata->lastDamage = defense->cost;
    if (TestColliderFlags(attack, 0x100))
        sabata->hitDirection = attack->direction;
    else
        sabata->hitDirection = Math_Atan2(defense->x - attack->x, defense->z - attack->z);
    sabata->hitSpeed = attack->responseParameter;
    rewardMask = attack->statRewardFlags;
    boss->base.hitStatRewardFlags = rewardMask;
    attributes = attack->reactionFlags;
    boss->base.hitReactionFlags = attributes;
    PlayerStats_AddContactHundredths(attack, defense, boss->base.contactHundredths);
    if (ContactCollider_TestReactionFlags(attack, 1))
        sabata->lightHit = 1;
    attributes = attack->reactionFlags;
    sabata->hitAttributes = attributes;
    sabata->contactHoldoff = attack->responseValue;
    PlayerStats_AddContactHundredths(attack, defense, 12);
}

/* Empty function; semantic role is not established. */

void SabataImpact_OnAttackContact(void)
{
}

void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void SabataImpact_InitAttackCollider(struct Sabata *sabata)
{
    struct ContactPackedVector size;
    struct ContactPackedVector offset;
    struct ContactCollider *collider = &sabata->attackCollider;
    size.x = 64;
    size.y = 128;
    size.z = 64;
    offset.x = 0;
    offset.y = 128;
    offset.z = 0;
    Collider_Init(collider, 0, 0x2001, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &sabata->graphics.position, 0);
    Collider_SetCallback(collider, SabataImpact_OnAttackContact, sabata);
    Collider_SetAttackProperties(collider, 0, 0, 0, 0, 0);
}

void Collider_SetBodyProperties(void *, s32, s32, s32);

void SabataImpact_InitBodyCollider(struct Sabata *sabata, s32 resource)
{
    struct ContactPackedVector size;
    struct ContactPackedVector offset;
    struct ContactCollider *collider = &sabata->bodyCollider;
    size.x = 128;
    size.y = 256;
    size.z = 128;
    offset.x = 0;
    offset.y = 128;
    offset.z = 0;
    Collider_Init(collider, 0, 0x5101, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &sabata->graphics.position, 0);
    Collider_SetCallback(collider, SabataImpact_OnBodyHit, sabata);
    Collider_SetBodyProperties(collider, resource, 0x802, 1);
    Collider_Refresh(collider);
}

void SabataImpact_InitProximityCollider(struct Sabata *sabata)
{
    struct ContactPackedVector size;
    struct ContactPackedVector offset;
    struct ContactCollider *collider = &sabata->proximityCollider;
    size.x = 256;
    size.y = 128;
    size.z = 256;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    Collider_Init(collider, 0, 0x4002, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &sabata->graphics.position, 0);
    Collider_SetCallback(collider, SabataImpact_OnProximityContact, sabata);
    Collider_SetBodyProperties(collider, 0, 0x802, 1);
    Collider_Refresh(collider);
}

/* The original ABI leaves r0 incidental; callers must not consume a defined result. */

u32 Sabata_ClearPendingHit(struct Sabata *sabata)
{
    sabata->lastDamage = 0;
    sabata->lightHit = 0;
    sabata->hitAttributes = 0;
}

s32 Sabata_IsBelowStageHealth(struct Sabata *sabata, s32 value)
{
    if (sabata->stage == 0) {
        if (value < sabata->stageHealth[0])
            return 1;
    } else if (sabata->stage == 1) {
        if (value < sabata->stageHealth[1])
            return 1;
    }
    return 0;
}

s32 Sabata_ClampDamageToStage(struct Sabata *sabata, s32 decrease)
{
    s32 result;
    s32 next = sabata->base.health - decrease;
    if (sabata->stage == 0) {
        s32 limit = sabata->stageHealth[0];
        if (next < limit) {
            result = sabata->base.health + 1;
            result -= limit;
            return result;
        }
    } else if (sabata->stage == 1) {
        s32 limit = sabata->stageHealth[1];
        if (next < limit) {
            result = sabata->base.health + 1;
            result -= limit;
            return result;
        }
    }
    return decrease;
}

extern s16 gSineTable[];

s32 Terrain_IsSegmentBelowHeightLimit(struct ContactPosition *, struct ContactPosition *, s32, s32);

static inline s32 SabataImpact_TruncateFixed(s32 components)
{
    if (components >= 0)
        return components >> 12;
    return -((-components) >> 12);
}

u8 Sabata_IsPathClearAhead(struct Sabata *sabata)
{
    struct ContactPosition point;
    u8 *anglePtr = &sabata->base.body.direction;
    struct ContactPosition *components = &point;
    u32 angle = *anglePtr;
    s32 speed = 256;
    s32 x = SabataImpact_TruncateFixed(gSineTable[(angle + 64) & 255] * 256);
    struct ContactPosition *destination;
    struct ContactPosition *origin;
    components->x = x;
    components->y = 0;
    components->z = SabataImpact_TruncateFixed(gSineTable[angle] * speed);
    destination = &point;
    origin = &sabata->base.body.position;
    destination->x += origin->x;
    destination->y += origin->y;
    destination->z += origin->z;
    if ((u8)Terrain_IsSegmentBelowHeightLimit(origin, &point, 2, 256))
        return 1;
    return 0;
}

s32 AreaEffect_IsPositionCovered(void *);

s32 Sabata_GetSunlight(struct Sabata *sabata)
{
    s32 result;
    if (gPlayerEffectPendingCount != 0) {
        result = 4;
    } else if (AreaEffect_IsPositionCovered(&sabata->base.body.position) == 0) {
        result = 0;
    } else {
        result = gGameState->sunLevel;
    }
    return result;
}

void Sabata_FindClearPointAround(struct Sabata *sabata, struct ContactPosition *out,
                                  u32 start)
{
    struct ContactPosition point;
    struct SceneActorBody *body = &sabata->base.body;
    s32 attempt = 0;
    u32 mask = 255;
    u32 speed = 256;
    struct ContactPosition *components = &point;
    struct ContactPosition *center = &sabata->base.body.position;
    for (; attempt <= 7; attempt++) {
        u32 angle = (start + (attempt << 5)) & mask;
        s32 x = SabataImpact_TruncateFixed(gSineTable[(angle + 64) & mask] * 256);
        components->x = x;
        components->y = 0;
        components->z = SabataImpact_TruncateFixed((gSineTable[angle & mask]) * speed);
        components->x += body->position.x;
        components->y += center->y;
        components->z += center->z;
        if ((u8)Terrain_IsSegmentBelowHeightLimit(center, &point, 3, 256)) {
            *out = point;
            return;
        }
    }
}
