#include "engine/math/hit_spark_random.h"
#include "bosses/nidhoggr/nidhoggr_duel.h"
#include "bosses/state_actor_action_entry.h"
#include "player/cutscene/player_cue_sequence.h"
#include "player/player.h"
#include "player/player_slot_status.h"
#include "script/demo_manager.h"
#include "bosses/nidhoggr/nidhoggr_duel_burst.h"
#include "effects/sprites/projected_display.h"

void NidhoggrDuel_RemoveSprite(struct NidhoggrDuel *p)
{
    Sprite_Remove(&p->drawable);
}

void Anim_RestartSequence(void *, void *, int, int, int);

void Collider_SetAttackProperties(void *, int, int, int, int, int);

void Collider_SetBodyProperties(void *, int, int, int);

void NidhoggrDuel_OnDamageCollision(struct ContactCollider *, struct ContactCollider *,
                                    struct NidhoggrDuel *);

void NidhoggrDuelMinionPool_SpawnActor(void *, void *, int);

int sub_08249350(int, int);

void DamageNumberDisplay_Show(void *, int, int, void *, void *, int);

void SparkParticle_Spawn(const void *, int, const void *, int, int, int, int, int);

void NidhoggrDuelOrb_BeginExpansion(void *);

void NidhoggrDuel_SpawnTargetedProjectile(struct NidhoggrDuel *, struct ContactPosition *, int);

void NidhoggrDuelMinionPool_BeginAllDeaths(void *);

void SceneActors_RunFirstEventScript(void *, void *);

void Bestiary_UnlockEntry(int);

void SceneActors_RunSecondEventScript(void *, void *);

u8 Sprite_BlinkUntilExpired(int *, int, int, int);

void SceneActors_RunStateCallback(u32);

int NidhoggrDuelMinionPool_GetActiveCount(void *);

void NidhoggrDuel_ProcessMessages(struct NidhoggrDuel *p);
void NidhoggrDuel_UpdateAnimationAndTargets(struct NidhoggrDuel *p);

void NidhoggrDuel_UpdateCollidersAndPalette(struct NidhoggrDuel *p);

void SceneActors_Destroy(struct NidhoggrDuel *);

struct NidhoggrDuel *SceneActors_GetBySlot(u32);

s32 NidhoggrDuel_Initialize(struct NidhoggrDuel *, u32);

void NidhoggrDuel_SetAnimation(struct NidhoggrDuel *p, int sequence, int start, int speed)
{
    p->base.animationOffset = 0;
    p->base.animationMirrored = speed;
    if (start) {
        Anim_RestartSequence(&p->animation, p->resource, (u16)sequence, p->base.animationOffset,
                             p->base.animationMirrored);
        p->base.animationFinished = 0;
    } else
        Anim_SetSequence(&p->animation, p->resource, (u16)sequence, p->base.animationOffset,
                         p->base.animationMirrored);
}

void Collision_CalculateDamageResponse(void *, void *);
void PlayerStats_AddContactHundredths(struct ContactCollider *, struct ContactCollider *, s32);

void NidhoggrDuel_OnDamageCollision(struct ContactCollider *source, struct ContactCollider *other,
                                    struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    u32 value;
    Collision_CalculateDamageResponse(source, other);
    PlayerStats_AddContactHundredths(source, other, p->contactReward);
    p->damage = other->cost;
    if (ContactCollider_TestFlags(source, 0x100))
        p->damageAngle = source->direction;
    else
        p->damageAngle = Math_Atan2(other->x - source->x, other->z - source->z);
    value = source->statRewardFlags;
    base->base.hitStatRewardFlags = value;
    value = source->reactionFlags;
    base->base.hitReactionFlags = value;
    PlayerStats_AddContactHundredths(source, other, base->base.contactHundredths);
    if (ContactCollider_TestReactionFlags(source, 4))
        p->special = 1;
}

void NidhoggrDuel_OnBodyCollision(void)
{
}

void NidhoggrDuel_InitBodyCollider(struct NidhoggrDuel *p)
{
    void *collider = &p->bodyCollider;
    struct GridAttackPacked size, offset;
    size.x = 64;
    size.y = 128;
    size.z = 64;
    offset.x = 0;
    offset.y = 128;
    offset.z = 0;
    Collider_Init(collider, 0, 0x2401, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &p->drawable.position, 0);
    Collider_SetCallback(collider, NidhoggrDuel_OnBodyCollision, p);
    Collider_SetAttackProperties(collider, p->attackPower, p->attackKind, 0, 0, p->attackParameter);
}

void NidhoggrDuel_InitDamageCollider(struct NidhoggrDuel *p, int mode)
{
    void *collider = &p->damageCollider;
    struct GridAttackPacked size, offset;
    size.x = 96;
    size.y = 128;
    size.z = 96;
    offset.x = 0;
    offset.y = 128;
    offset.z = 0;
    Collider_Init(collider, 0, 0x5101, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &p->drawable.position, 0);
    Collider_SetCallback(collider, NidhoggrDuel_OnDamageCollision, p);
    Collider_SetBodyProperties(collider, mode, 0x808, 4);
    Collider_Refresh(collider);
}

void NidhoggrDuel_GetGridPosition(struct SceneVec *position, int x, int z)
{
    if (x != 1 || z) {
        position->x = (x << 8) + 0xa80;
        position->y = 256;
        position->z = (z << 8) + 0xa80;
    }
}

void NidhoggrDuel_SpawnGridContact(struct NidhoggrDuel *p, int x, int z)
{
    struct SceneVec pos;
    NidhoggrDuel_GetGridPosition(&pos, x, z);
    NidhoggrDuelMinionPool_SpawnActor(p->contactPool, &pos, x + z * 3);
}

static inline int NidhoggrDuel_RandomColumn(u16 *table)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return sub_08249350(table[gRandomIndex], 3);
}

void NidhoggrDuel_SpawnGridPattern(struct NidhoggrDuel *p)
{
    if (p->base.playerPositions[0]->z < 0xc00) {
        NidhoggrDuel_SpawnGridContact(p, 0, 0);
        NidhoggrDuel_SpawnGridContact(p, 2, 0);
        NidhoggrDuel_SpawnGridContact(p, 0, 1);
        NidhoggrDuel_SpawnGridContact(p, 1, 1);
        NidhoggrDuel_SpawnGridContact(p, 2, 1);
        NidhoggrDuel_SpawnGridContact(p, NidhoggrDuel_RandomColumn(gRandomTable), 2);
        NidhoggrDuel_SpawnGridContact(p, NidhoggrDuel_RandomColumn(gRandomTable), 3);
        NidhoggrDuel_SpawnGridContact(p, NidhoggrDuel_RandomColumn(gRandomTable), 4);
    } else {
        NidhoggrDuel_SpawnGridContact(p, 0, 1);
        NidhoggrDuel_SpawnGridContact(p, 1, 1);
        NidhoggrDuel_SpawnGridContact(p, 2, 1);
        NidhoggrDuel_SpawnGridContact(p, NidhoggrDuel_RandomColumn(gRandomTable), 2);
        NidhoggrDuel_SpawnGridContact(p, NidhoggrDuel_RandomColumn(gRandomTable), 3);
        NidhoggrDuel_SpawnGridContact(p, NidhoggrDuel_RandomColumn(gRandomTable), 4);
    }
}

static inline void NidhoggrDuel_SetState(struct NidhoggrDuel *p, void (*fn)(void *), int id)
{
    p->base.actionState = id;
    p->base.actionCallback = fn;
    p->base.callbackFrame = 0;
    p->base.actionChanged = 1;
    p->base.reactionPhase = 0;
    p->base.reactionTimer = 0;
}

void *BouncingBomb_Spawn(void *, void *, void *, s32, s32, s32, s32);
static inline u32 NidhoggrDuel_RandomValue(void)
{
    const u16 *table = gRandomTable;
    u32 *index = &gRandomIndex;
    *index = (*index + 1) & 1023;
    return table[*index];
}
static inline void NidhoggrDuel_OffsetCoordinate(volatile s16 *coordinate, u32 random)
{
    u16 value = *coordinate;
    u32 rounded = ~255 & value;
    u8 center = 128;
    *coordinate = (rounded + ((random & 63) + center)) - 32;
}
void NidhoggrDuel_SpawnTargetedProjectile(struct NidhoggrDuel *actor,
                                          struct ContactPosition *point, int kind)
{
    struct ContactPosition velocity;
    struct SceneVec position;
    struct ContactPosition target;
    struct ContactPosition original;
    s16 *pos;
    struct ContactPosition *dest;
    ZeroFill8(&velocity);
    pos = (s16 *)&position;
    original = *point;
    *(struct ContactPosition *)&position = *point;
    NidhoggrDuel_OffsetCoordinate(&pos[0], NidhoggrDuel_RandomValue());
    pos[1] += 1024;
    NidhoggrDuel_OffsetCoordinate(&pos[2], NidhoggrDuel_RandomValue());
    dest = &target;
    *dest = original;
    BouncingBomb_Spawn(&position, &velocity, dest, actor->projectileDamage, 50, kind, 0);
}

int NidhoggrDuel_OnDamage(struct NidhoggrDuel *p, int kind, int damage)
{
    /* Keep the transform base live: direct actor fields change register allocation. */
    struct SceneActorBody *position = &p->base.body;
    struct GridAttackPacked size;
    switch (kind) {
        case 0:
            if (damage > 0) {
                size.x = 32;
                size.y = 0;
                size.z = 32;
                DamageNumberDisplay_Show(&p->damageCollider, damage, 0, &position->position, &size,
                                         1);
            }
            SceneActorState_StartAction((struct StateActor *)p, 1, 0, 0);
            NidhoggrDuel_SetState(p, NidhoggrDuel_UpdateDamageHold, 5);
            break;
        case 2:
            SceneActorState_StartAction((struct StateActor *)p, 1, 0, 1);
            NidhoggrDuel_SetState(p, NidhoggrDuel_UpdateDamageRecovery, 6);
            p->damageAngle = position->direction;
            break;
        case 1: {
            p->damageAngle = p->base.players[0]->unk2D;
            NidhoggrDuel_AddFlags(p, 2);
            SceneActorState_StartAction((struct StateActor *)p, 1, 0, 3);
            NidhoggrDuel_SetState(p, NidhoggrDuel_UpdateDeathState, 8);
        } break;
    }
    return 1;
}

void NidhoggrDuel_ResetAttackAnimationHistory(struct NidhoggrDuel *p)
{
    p->attackAnimationHistory = 0;
}

int NidhoggrDuel_SelectAttackAnimation(struct NidhoggrDuel *p)
{
    int i, index;
    int value;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    value = *(gRandomTable + gRandomIndex);
    value &= 3;
    for (i = value; i < value + 4; i++) {
        index = i & 3;
        if (!((p->attackAnimationHistory >> index) & 1)) {
            p->attackAnimationHistory |= 1 << index;
            return index + 4;
        }
    }
    index = value;
    p->attackAnimationHistory = 1 << index;
    return index + 4;
}

void NidhoggrDuel_EmitSpriteParticles(struct NidhoggrDuel *p)
{
    struct ContactSwarmSprite *graphics = &p->drawable;
    struct GridAttackPacked size;
    int i;
    for (i = 0; i < 2; i++) {
        u32 angle, count;
        u32 index;
        u32 *indexPtr;
        u32 value;
        u32 speed;
        size.x = 164;
        size.y = 16;
        size.z = 164;
        indexPtr = &gRandomIndex;
        value = (u32)gRandomTable;
        index = HitSpark_NextIndex(*indexPtr, 1023);
        angle = (u8)HitSpark_Sample(value, index);
        index = HitSpark_NextIndex(index, 1023);
        count = (HitSpark_Sample(value, index) & 3) + 2;
        index = HitSpark_NextIndex(index, 1023);
        *indexPtr = index;
        speed = (HitSpark_Sample(value, index) & 3) + 20;
        value = 3;
        SparkParticle_Spawn(&graphics->position, value, &size, angle, count, speed, 2, 2);
    }
}

void NidhoggrDuel_RequestLinkedActorState(struct NidhoggrDuel *p)
{
    struct SceneEventCommand *packet = &p->packet;
    if (p->linkedActorId && p->linkedActorPhase != 0) {
        p->linkedActorPhase = 0;
        packet->id = p->linkedActorId;
        packet->receiverKind = 5;
        packet->trigger = 0;
        packet->unknown4 = 0;
        packet->kind = 1;
        packet->argumentCount = 1;
        packet->value = 3;
        SceneMessages_Send(packet);
    }
}

void NidhoggrDuel_NotifyLinkedActorLatePhase(struct NidhoggrDuel *p)
{
    struct SceneEventCommand *packet = &p->packet;
    if (p->linkedActorId && p->linkedActorPhase != 1) {
        p->linkedActorPhase = 1;
        packet->id = p->linkedActorId;
        packet->receiverKind = 5;
        packet->trigger = 0;
        packet->unknown4 = 0;
        packet->kind = 92;
        packet->argumentCount = 0;
        SceneMessages_Send(packet);
    }
}

static inline void NidhoggrDuel_SetFacing(struct NidhoggrDuel *p, int angle)
{
    u32 value;
    s32 shifted;
    p->base.body.direction = angle;
    shifted = (p->base.body.direction + 96) >> 6;
    value = 3;
    value &= shifted;
    p->base.animationFacing4 = value;
    shifted = (p->base.body.direction + 112) >> 5;
    value = 7;
    value &= shifted;
    p->base.animationFacing8 = value;
}

void NidhoggrDuel_UpdateIdle(struct NidhoggrDuel *p)
{
    if (!p->base.locked)
        NidhoggrDuel_SetFacing(p, p->base.playerBearings[0]);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        if (p->base.locked)
            NidhoggrDuel_SetFacing(p, p->base.savedFacing);
        NidhoggrDuel_SetAnimation(p, 2, 1, 0);
    }
    if (!p->base.actionTryUpdate(p)) {
        NidhoggrDuel_AddFlags(p, 64);
        p->base.actionReset(p);
    }
}

void NidhoggrDuel_UpdateGridAttack(struct NidhoggrDuel *p, int tick)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetFacing(p, p->base.playerBearings[0]);
        NidhoggrDuel_ResetAttackAnimationHistory(p);
        NidhoggrDuel_SetAnimation(p, NidhoggrDuel_SelectAttackAnimation(p), 1, 8);
        Sound_PlaySongChecked(1355);
    }
    if (p->base.actionTryUpdate(p))
        return;
    NidhoggrDuel_AddFlags(p, 64);
    if (p->base.actionReset(p))
        return;
    if (tick == 8)
        NidhoggrDuel_SpawnGridPattern(p);
    if (p->base.animationFinished) {
        NidhoggrDuel_SetAnimation(p, NidhoggrDuel_SelectAttackAnimation(p), 1, 8);
        if (tick > 31)
            p->base.actionFinished = 1;
    }
}

void NidhoggrDuel_UpdateElevatedGridAttack(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetFacing(p, p->base.playerBearings[0]);
        NidhoggrDuel_SetAnimation(p, 3, 1, 8);
        p->stage = 0;
        p->counter = 0;
        NidhoggrDuel_ResetAttackAnimationHistory(p);
        Sound_PlaySongChecked(955);
    }
    p->phaseTimer = 240;
    p->damage = 0;
    p->special = 0;
    NidhoggrDuel_AddFlags(p, 12);
    if (p->base.actionReset(p))
        return;
    switch (p->stage) {
        case 0:
            p->counter++;
            ProjectedDisplay_SetHeight(p->projectedDisplay, p->counter * 4);
            if (p->counter > 31) {
                p->stage++;
                p->counter = 0;
                NidhoggrDuelOrb_BeginExpansion(p->orbitContact);
            }
            break;
        case 1:
            p->counter++;
            if (p->counter > 3) {
                p->stage++;
                p->counter = 0;
            }
            break;
        case 2:
            if (p->counter == 10)
                Sound_PlaySongChecked(1358);
            if (p->counter > 129) {
                p->stage++;
                p->counter = 0;
                NidhoggrDuel_SetAnimation(p, 3, 1, 12);
            }
            break;
        case 3:
            if (p->counter == 6)
                NidhoggrDuel_SpawnGridPattern(p);
        case 4:
        case 5:
        case 6:
            if (p->counter > 5) {
                p->stage++;
                p->counter = 0;
                NidhoggrDuel_SetAnimation(p, NidhoggrDuel_SelectAttackAnimation(p), 1, 8);
            }
            break;
        case 7:
            if (p->counter > 9) {
                p->stage++;
                p->counter = 0;
                Sound_PlaySongChecked(955);
            }
            break;
        case 8:
            p->counter++;
            ProjectedDisplay_SetHeight(p->projectedDisplay, (32 - p->counter) * 4);
            if (p->counter > 31) {
                p->stage++;
                p->counter = 0;
            }
            break;
        case 9:
            if (p->counter > 9) {
                p->stage++;
                p->counter = 0;
                base->base.actionFinished = 1;
            }
            break;
    }
    p->counter++;
}

extern u16 gEffectRandomSamples[];

void NidhoggrDuel_UpdateTargetedAttack(struct NidhoggrDuel *p, int tick)
{
    struct NidhoggrDuel *base = p;
    int random;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetFacing(p, p->base.playerBearings[0]);
        NidhoggrDuel_ResetAttackAnimationHistory(p);
        NidhoggrDuel_SetAnimation(p, NidhoggrDuel_SelectAttackAnimation(p), 1, 8);
        gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
        random = gEffectRandomSamples[gEffectRandomTableIndex];
        if (random <= 32767)
            Sound_PlaySongChecked(1356);
    }
    if (p->base.actionTryUpdate(p))
        return;
    NidhoggrDuel_AddFlags(p, 64);
    if (p->base.actionReset(p))
        return;
    if (tick == 8)
        NidhoggrDuel_SpawnTargetedProjectile(base, (struct ContactPosition *)p->base.playerPositions[0],
                                             base->targetAttackParameter);
    if (p->base.animationFinished)
        p->base.actionFinished = 1;
}

void NidhoggrDuel_UpdateDamageHold(struct NidhoggrDuel *p)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(p, 8, 1, 8);
    }
    p->damage = 0;
    p->special = 0;
    NidhoggrDuel_AddFlags(p, 12);
    p->base.actionFlags |= 64;
}

void NidhoggrDuel_UpdateDamageRecovery(struct NidhoggrDuel *p, int tick)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(p, 8, 1, 8);
    }
    p->damage = 0;
    p->special = 0;
    NidhoggrDuel_AddFlags(p, 12);
    if (!p->base.actionReset(p) && tick > 19)
        p->base.actionFinished = 1;
}

void NidhoggrDuel_UpdateStaggerState(struct NidhoggrDuel *p)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(p, 8, 1, 8);
        NidhoggrDuelMinionPool_BeginAllDeaths(p->contactPool);
        Sound_PlaySongChecked(1359);
    }
    p->reactionCooldown = 6;
    p->damage = 0;
    p->special = 0;
    NidhoggrDuel_AddFlags(p, 12);
    if (p->base.animationFinished)
        NidhoggrDuel_SetState(p, NidhoggrDuel_UpdateIdle, 1);
    else
        p->base.actionFlags |= 1;
}

static inline void NidhoggrDuel_SetDeathEffect(struct NidhoggrDuel *p, int mode, int id,
                                               int duration)
{
    p->effectId = id;
    p->effectMode = mode;
    p->effectDuration = duration;
    if (p->effectMode == 2) {
        u32 value = duration == 5 ? 1 : 2;
        p->effectVariant = value;
    } else if (p->effectMode == 1)
        p->effectVariant = 0;
}

void NidhoggrDuel_UpdateDeathState(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(p, 10, 1, 8);
        SceneActors_RunFirstEventScript(p, &p->drawable.position);
        NidhoggrDuelMinionPool_BeginAllDeaths(p->contactPool);
        NidhoggrDuel_SetDeathEffect(p, 2, 349, 1);
        base->stage = 0;
        base->counter = 0;
        Sound_PlaySongChecked(958);
    }
    if (p->base.animationFinished && !base->stage) {
        Bestiary_UnlockEntry(80);
        SceneActors_RunSecondEventScript(p, &base->drawable.position);
        base->stage++;
    }
    NidhoggrDuel_AddFlags(p, 13);
}

void NidhoggrDuel_UpdateHiddenState(struct NidhoggrDuel *p)
{
    if (p->base.actionChanged)
        p->base.actionChanged = 0;
    p->damage = 0;
    p->special = 0;
    NidhoggrDuel_AddFlags(p, 28);
    p->base.actionReset(p);
}

void NidhoggrDuel_UpdateIdleState(struct NidhoggrDuel *s)
{
    if (s->base.actionChanged) {
        s->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(s, 2, 1, 0);
    }
    s->damage = 0;
    s->special = 0;
    NidhoggrDuel_AddFlags(s, 12);
    Callback_InvokeActor(s, s->base.actionReset);
}

void NidhoggrDuel_UpdateAnimationNineState(struct NidhoggrDuel *p)
{
    /* Keep the transform base live: direct actor fields change register allocation. */
    struct SceneActorBody *position = &p->base.body;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(p, 9, 1, 8);
        p->base.targetPosition = position->position;
    }
    p->damage = 0;
    p->special = 0;
    NidhoggrDuel_AddFlags(p, 12);
    if (!p->base.actionReset(p)) {
        p->reactionCooldown = 6;
        if (p->base.animationFinished)
            p->base.actionFinished = 1;
    }
}

void NidhoggrDuel_UpdateAnimationElevenState(struct NidhoggrDuel *s)
{
    if (s->base.actionChanged) {
        s->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(s, 11, 1, 8);
    }
    s->damage = 0;
    s->special = 0;
    NidhoggrDuel_AddFlags(s, 12);
    Callback_InvokeActor(s, s->base.actionReset);
}

void NidhoggrDuel_UpdateAlternateIdleState(struct NidhoggrDuel *s)
{
    if (s->base.actionChanged) {
        s->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(s, 2, 1, 0);
    }
    s->damage = 0;
    s->special = 0;
    NidhoggrDuel_AddFlags(s, 12);
    Callback_InvokeActor(s, s->base.actionReset);
}

void NidhoggrDuel_UpdateRandomAnimationState(struct NidhoggrDuel *p, int tick)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_ResetAttackAnimationHistory(p);
        NidhoggrDuel_SetAnimation(p, NidhoggrDuel_SelectAttackAnimation(p), 1, 8);
    }
    p->damage = 0;
    p->special = 0;
    NidhoggrDuel_AddFlags(p, 12);
    if (!p->base.actionReset(p) && p->base.animationFinished) {
        NidhoggrDuel_SetAnimation(p, NidhoggrDuel_SelectAttackAnimation(p), 1, 8);
        if (tick > 31)
            p->base.actionFinished = 1;
    }
}

void NidhoggrDuel_UpdateAnimationThreeState(struct NidhoggrDuel *p)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(p, 3, 1, 8);
    }
    p->damage = 0;
    p->special = 0;
    NidhoggrDuel_AddFlags(p, 12);
    if (!p->base.actionReset(p) && p->base.animationFinished)
        p->base.actionFinished = 1;
}

void NidhoggrDuel_UpdateFastAnimationThreeState(struct NidhoggrDuel *p)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(p, 3, 1, 12);
    }
    p->damage = 0;
    p->special = 0;
    NidhoggrDuel_AddFlags(p, 12);
    if (!p->base.actionReset(p) && p->base.animationFinished)
        p->base.actionFinished = 1;
}

void NidhoggrDuel_UpdateTimedHideState(struct NidhoggrDuel *p, int tick)
{
    struct NidhoggrDuel *base = p;
    /* Keep the transform base live: direct actor fields change register allocation. */
    struct SceneActorBody *position = &p->base.body;
    int done;
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        NidhoggrDuel_SetAnimation(p, 11, 1, 8);
        p->base.targetPosition = position->position;
    }
    done = 0;
    if (Sprite_BlinkUntilExpired(&done, tick, 10, 30)) {
        NidhoggrDuel_AddFlags(p, 16);
    } else if (done) {
        NidhoggrDuel_AddFlags(p, 16);
    }
    base->damage = 0;
    base->special = 0;
    NidhoggrDuel_AddFlags(p, 12);
    if (!p->base.actionReset(p) && tick > 59)
        p->base.actionFinished = 1;
}

void NidhoggrDuel_RunStateIfUnpaused(u32 a)
{
    if (!PlayerSlot_ReadStatus(0, 4))
        SceneActors_RunStateCallback(a);
}

static void (*sNidhoggrDuelRequestedStateHandlers[])() = {
    NULL,
    NidhoggrDuel_UpdateIdle,
    NidhoggrDuel_UpdateGridAttack,
    NidhoggrDuel_UpdateElevatedGridAttack,
    NidhoggrDuel_UpdateTargetedAttack,
    NidhoggrDuel_UpdateDamageHold,
    NidhoggrDuel_UpdateDamageRecovery,
    NidhoggrDuel_UpdateStaggerState,
    NidhoggrDuel_UpdateDeathState,
    NidhoggrDuel_UpdateHiddenState,
    NidhoggrDuel_UpdateIdleState,
    NidhoggrDuel_UpdateAnimationNineState,
    NidhoggrDuel_UpdateAnimationElevenState,
    NidhoggrDuel_UpdateAlternateIdleState,
    NidhoggrDuel_UpdateRandomAnimationState,
    NidhoggrDuel_UpdateAnimationThreeState,
    NidhoggrDuel_UpdateFastAnimationThreeState,
    NidhoggrDuel_UpdateTimedHideState,
};

u32 NidhoggrDuel_ApplyRequestedState(struct NidhoggrDuel *p)
{
    void (*callback)(void *);
    if (p->base.actionAnimation == 0 || p->base.actionAnimation > 18)
        return 0;
    callback = sNidhoggrDuelRequestedStateHandlers[p->base.actionAnimation];
    p->base.actionState = p->base.actionAnimation;
    p->base.actionCallback = callback;
    p->base.callbackFrame = 0;
    p->base.actionChanged = 1;
    p->base.reactionPhase = 0;
    p->base.reactionTimer = 0;
    return 1;
}

int NidhoggrDuel_ApplyPendingDamage(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    u8 *specialPtr;
    int value;
    int *accum;
    /* Keep the transform base live: direct actor fields change register allocation. */
    struct SceneActorBody *position = &p->base.body;
    void *collider = &p->damageCollider;
    int damage, special;
    struct GridAttackPacked size;
    damage = p->damage;
    specialPtr = &p->special;
    special = *specialPtr;
    p->damage = 0;
    *specialPtr = 0;
    if (damage > 0) {
        int react = 0;
        p->base.health -= damage;
        accum = &p->accumulated;
        value = *accum + damage;
        *accum = value;
        if (value >= p->threshold) {
            *accum = 0;
            react = 1;
        }
        p->stun = 15;
        p->flash = 10;
        if (special)
            p->animData.palette = p->specialDamageGraphics;
        else
            p->animData.palette = p->normalDamageGraphics;
        size.x = 16;
        size.y = 0;
        size.z = 16;
        DamageNumberDisplay_Show(collider, damage, 0, &position->position, &size, 1);
        if (base->base.health <= 0) {
            base->base.health = 0;
            NidhoggrDuel_AddFlags(base, 2);
            NidhoggrDuel_SetState(base, NidhoggrDuel_UpdateDeathState, 8);
            return 1;
        }
        if (special) {
            NidhoggrDuel_AddFlags(base, 0x80000);
        }
        if (react) {
            base->base.actionFlags |= 1;
            NidhoggrDuel_SetState(base, NidhoggrDuel_UpdateStaggerState, 7);
            return 1;
        }
        p->shake = 3;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        p->shakeAngle = *(u16 *)((RANDOM_TABLE_ADDR) + (gRandomIndex * 2));
        Sound_PlaySongChecked(318);
    }
    return 0;
}

static inline void NidhoggrDuel_SelectAction(struct NidhoggrDuel *p, int id)
{
    p->base.actionPhase = id;
    p->base.actionTimer = 0;
    p->base.actionEnter = 1;
}

int NidhoggrDuel_SelectNextAction(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    if (p->forceAction) {
        p->forceAction = 0;
        NidhoggrDuel_SelectAction(p, 2);
        return 1;
    } else {
        if (NidhoggrDuelBurst_GetEnabled(p->contactBurst)) {
            NidhoggrDuel_SelectAction(p, 3);
        } else if (p->attackCount >= p->attackLimit) {
            if (NidhoggrDuelMinionPool_GetActiveCount(p->contactPool) > 0)
                NidhoggrDuelMinionPool_BeginAllDeaths(p->contactPool);
            NidhoggrDuel_SelectAction(p, 1);
        } else {
            NidhoggrDuel_SelectAction(base, 3);
        }
    }
    return 0;
}

static inline u8 NidhoggrDuel_TakeActionEntry(struct NidhoggrDuel *p)
{
    if (p->base.actionEnter) {
        p->base.actionEnter = 0;
        p->base.actionFinished = 0;
        return TRUE;
    }
    return FALSE;
}

static inline void NidhoggrDuel_BeginIdleWait(struct NidhoggrDuel *actor, u16 duration)
{
    SceneActorState_StartAction((struct StateActor *)actor, 0, 0, 0);
    actor->actionDuration = duration;
}

void SceneActors_ConfigureEffect(void *, s32, s32, s32);
static inline u16 NidhoggrDuel_GetMessageY(struct NidhoggrDuel *p)
{
    return p->base.body.position.y;
}
void NidhoggrDuel_ProcessMessages(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    struct SceneEventReceiver *receiver = &p->base.messages.queue;
    s32 i = 0;
    if (i < receiver->count[gSceneEventDispatchState->phase]) {
        do {
            struct SceneEventDispatchState *controller = gSceneEventDispatchState;
            struct SceneEventCommand *command = receiver->pending[controller->phase][i];
            SceneMessages_SetPendingTrigger(receiver, command);
            switch (command->kind) {
                case 0:
                    SceneActorState_StartAction((struct StateActor *)p, 2, 0, 0);
                    break;

                case 1:
                    p->base.savedFacing = (command->value + 5) << 5;
                    SceneActorState_StartAction((struct StateActor *)p, 2, 0, 1);
                    break;

                case 10:
                    SceneActorState_StartAction((struct StateActor *)p, 2, 0, 2);
                    break;

                case 11:
                    SceneActorState_StartAction((struct StateActor *)p, 2, 0, 3);
                    break;

                case 29:
                    SceneActorState_StartAction((struct StateActor *)p, 2, 0, 4);
                    break;

                case 30:
                    SceneActorState_StartAction((struct StateActor *)p, 2, 0, 5);
                    break;

                case 31:
                    SceneActorState_StartAction((struct StateActor *)p, 2, 0, 6);
                    break;

                case 32:
                    SceneActorState_StartAction((struct StateActor *)p, 2, 0, 7);
                    break;

                case 18:
                    SceneActorState_StartAction((struct StateActor *)p, 2, 0, 8);
                    break;

                case 9:
                    SceneActors_ConfigureEffect(p, command->value, 180, 180);
                    Trigger_ConsumePending(&p->base.messages.queue, 1);
                    break;

                case 17:
                    base->messageParameter = command->value;
                    Trigger_ConsumePending(&p->base.messages.queue, 1);
                    break;

                case 2: {
                    p->base.body.position.x = (((u16 *)command)[4]);
                    p->base.body.position.y = (((u16 *)command)[5]);
                    p->base.body.position.z = (((u16 *)command)[6]);
                    base->drawable.position.x = p->base.body.position.x;
                    base->drawable.position.y = (base->height + NidhoggrDuel_GetMessageY(p));
                    base->drawable.position.z = p->base.body.position.z;
                    Trigger_ConsumePending(&p->base.messages.queue, 1);
                    break;
                }
            }

            i++;
        } while (i < receiver->count[gSceneEventDispatchState->phase]);
    }
}

void NidhoggrDuel_UpdateStateNineAction(struct NidhoggrDuel *p)
{
    if (NidhoggrDuel_TakeActionEntry(p)) {
        NidhoggrDuel_RequestAnimation(p, 9);
        Trigger_ConsumePending(&p->base.messages.queue, 1);
    }
    p->base.actionTimer++;
}

static inline u8 NidhoggrDuel_TakeActionEntryViaPointer(struct NidhoggrDuel *p)
{
    u8 *q = &p->base.actionEnter;
    if (*q) {
        *q = 0;
        q--;
        *q = 0;
        return 1;
    }
    return 0;
}

void NidhoggrDuel_UpdateIdleAction(struct NidhoggrDuel *p)
{
    u8 r = NidhoggrDuel_TakeActionEntryViaPointer(p);
    if (r == 1) {
        p->base.actionAnimation = r;
        Trigger_ConsumePending(&p->base.messages.queue, 1);
    }
    p->base.actionTimer++;
}

static inline u8 NidhoggrDuel_TakeActionEntryBool(struct NidhoggrDuel *p)
{
    if (p->base.actionEnter) {
        p->base.actionEnter = 0;
        p->base.actionFinished = 0;
        return 1;
    }
    return 0;
}

void NidhoggrDuel_UpdateStateElevenAction(struct NidhoggrDuel *p)
{
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 11);
    }
    if (p->base.actionFinished) {
        SceneActorState_StartAction((struct StateActor *)p, 2, 0, 4);
        Trigger_ConsumePending(&p->base.messages.queue, 1);
    } else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdateStateTwelveAction(struct NidhoggrDuel *p)
{
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 0xC);
    }
    if (p->base.actionFinished)
        Trigger_ConsumePending(&p->base.messages.queue, 1);
    else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdateStateThirteenAction(struct NidhoggrDuel *p)
{
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 0xD);
    }
    if (p->base.actionFinished)
        Trigger_ConsumePending(&p->base.messages.queue, 1);
    else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdateAnimationFourteen(struct NidhoggrDuel *p)
{
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 14);
    }
    if (p->base.actionFinished) {
        SceneActorState_StartAction((struct StateActor *)p, 2, 0, 4);
        Trigger_ConsumePending(&p->base.messages.queue, 1);
    } else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdateAnimationFifteen(struct NidhoggrDuel *p)
{
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 0xF);
    }
    if (p->base.actionFinished)
        Trigger_ConsumePending(&p->base.messages.queue, 1);
    else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdateAnimationSixteen(struct NidhoggrDuel *p)
{
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 16);
    }
    if (p->base.actionFinished) {
        SceneActorState_StartAction((struct StateActor *)p, 2, 0, 4);
        Trigger_ConsumePending(&p->base.messages.queue, 1);
    } else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdateAnimationSeventeen(struct NidhoggrDuel *p)
{
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 0x11);
    }
    if (p->base.actionFinished) {
        SceneActorState_StartAction((struct StateActor *)p, 2, 0, 0);
        Trigger_ConsumePending(&p->base.messages.queue, 1);
    } else
        p->base.actionTimer++;
}

static void (*sNidhoggrDuelSpecialAnimationHandlers[])() = {
    NidhoggrDuel_UpdateStateNineAction,     NidhoggrDuel_UpdateIdleAction,
    NidhoggrDuel_UpdateStateElevenAction,   NidhoggrDuel_UpdateStateTwelveAction,
    NidhoggrDuel_UpdateStateThirteenAction, NidhoggrDuel_UpdateAnimationFourteen,
    NidhoggrDuel_UpdateAnimationFifteen,    NidhoggrDuel_UpdateAnimationSixteen,
    NidhoggrDuel_UpdateAnimationSeventeen,
};

void NidhoggrDuel_DispatchSpecialAnimation(struct NidhoggrDuel *p)
{
    Callback_InvokeActor(p, (void *)sNidhoggrDuelSpecialAnimationHandlers[p->base.actionPhase]);
}

int NidhoggrDuel_TryStartDamageReaction(struct NidhoggrDuel *p)
{
    if (p->base.health <= 0 && p->base.vulnerable) {
        NidhoggrDuel_AddFlags(p, 2);
        NidhoggrDuel_SetState(p, NidhoggrDuel_UpdateDeathState, 8);
    }
    p->base.vulnerable = 0;
    if (NidhoggrDuel_TestFlags(p, 2)) {
        SceneActorState_StartAction((struct StateActor *)p, 1, 0, 3);
        return 1;
    } else if (p->base.actionFlags & 1) {
        SceneActorState_StartAction((struct StateActor *)p, 1, 0, 2);
        return 1;
    }
    return 0;
}

void NidhoggrDuel_UpdateWaitAction(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    p->base.vulnerable = 1;
    if (NidhoggrDuel_TakeActionEntryBool(p) == 1)
        base->base.actionAnimation = 1;
    if (base->base.actionTimer > p->actionDuration) {
        if (NidhoggrDuel_SelectNextAction(p))
            return;
    }
    base->base.actionTimer++;
}

void NidhoggrDuel_UpdateActionTwo(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    p->base.vulnerable = 1;
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 2);
    }
    if (p->base.actionFinished) {
        NidhoggrDuel_BeginIdleWait(base, 60);
    } else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdateDeathAction(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    p->base.vulnerable = 1;
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 3);
    }
    if (p->base.actionFinished) {
        NidhoggrDuel_BeginIdleWait(base, 60);
    } else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdateAttackAction(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    p->base.vulnerable = 1;
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 4);
    }
    if (p->base.actionFinished) {
        int duration;
        int healthRatio = p->base.healthRatio;
        if (healthRatio < 64)
            duration = base->lowHealthAttackRecovery;
        else
            duration = base->attackRecovery;
        NidhoggrDuel_BeginIdleWait(base, duration);
    } else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdateAnimationFive(struct NidhoggrDuel *p)
{
    if (NidhoggrDuel_TakeActionEntry(p)) {
        NidhoggrDuel_RequestAnimation(p, 5);
    }
    p->base.actionTimer++;
}

void NidhoggrDuel_UpdateRecoveryAction(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    if (NidhoggrDuel_TakeActionEntryBool(p)) {
        NidhoggrDuel_RequestAnimation(p, 6);
    }
    if (p->base.actionFinished) {
        NidhoggrDuel_BeginIdleWait(base, 30);
    }
    p->base.actionTimer++;
}

void NidhoggrDuel_UpdateDamageAction(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    if (NidhoggrDuel_TakeActionEntryBool(p) == 1) {
        NidhoggrDuel_RequestAnimation(p, 7);
        base->forceAction = 1;
    }
    if (!NidhoggrDuel_TestFlags(p, 1)) {
        NidhoggrDuel_BeginIdleWait(base, 30);
    } else
        p->base.actionTimer++;
}

void NidhoggrDuel_UpdatePassiveAction(struct NidhoggrDuel *p)
{
    if (p->base.actionEnter) {
        p->base.actionEnter = 0;
        p->base.actionFinished = 0;
    }
    p->base.actionTimer++;
}

static void (*sNidhoggrDuelNormalActionHandlers[])() = {
    NidhoggrDuel_UpdateWaitAction,
    NidhoggrDuel_UpdateActionTwo,
    NidhoggrDuel_UpdateDeathAction,
    NidhoggrDuel_UpdateAttackAction,
};

void NidhoggrDuel_DispatchNormalAction(struct NidhoggrDuel *p)
{
    Callback_InvokeActor(p, (void *)sNidhoggrDuelNormalActionHandlers[p->base.actionPhase]);
}

static void (*sNidhoggrDuelReactionActionHandlers[])() = {
    NidhoggrDuel_UpdateAnimationFive,
    NidhoggrDuel_UpdateRecoveryAction,
    NidhoggrDuel_UpdateDamageAction,
    NidhoggrDuel_UpdatePassiveAction,
};

void NidhoggrDuel_DispatchReactionAction(struct NidhoggrDuel *p)
{
    Callback_InvokeActor(p, (void *)sNidhoggrDuelReactionActionHandlers[p->base.actionPhase]);
}

static void (*sNidhoggrDuelNormalActionUpdates[])() = {
    NidhoggrDuel_DispatchNormalAction,
};

void NidhoggrDuel_UpdateNormalActions(struct NidhoggrDuel *p)
{
    if (!PlayerSlot_ReadStatus(0, 4)) {
        if (NidhoggrDuel_TryStartDamageReaction(p) == 0) {
            Callback_InvokeActor(p, (void *)sNidhoggrDuelNormalActionUpdates[p->base.actionIndex]);
        }
    }
}

static void (*sNidhoggrDuelReactionActionUpdates[])() = {
    NidhoggrDuel_DispatchReactionAction,
};

void NidhoggrDuel_UpdateReactionActions(struct NidhoggrDuel *p)
{
    Callback_InvokeActor(p, (void *)sNidhoggrDuelReactionActionUpdates[p->base.actionIndex]);
}

static void (*sNidhoggrDuelSpecialActionUpdates[])() = {
    NidhoggrDuel_DispatchSpecialAnimation,
};

void NidhoggrDuel_UpdateSpecialActions(struct NidhoggrDuel *p)
{
    Callback_InvokeActor(p, (void *)sNidhoggrDuelSpecialActionUpdates[p->base.actionIndex]);
}

static void (*sNidhoggrDuelControllerUpdates[])() = {
    NidhoggrDuel_UpdateNormalActions,
    NidhoggrDuel_UpdateReactionActions,
    NidhoggrDuel_UpdateSpecialActions,
};

void NidhoggrDuel_UpdateActionController(struct NidhoggrDuel *p)
{
    p->base.unkA1 = 0;
    Callback_InvokeActor(p, (void *)sNidhoggrDuelControllerUpdates[p->base.actionMode]);
}

void SceneActors_UpdateTargetMetrics(void *);
static inline s32 NidhoggrDuel_Truncate12(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}

void NidhoggrDuel_UpdateAnimationAndTargets(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *owner = p;
    struct SceneActorBody *body = &p->base.body;
    s32 height;
    u32 i;
    NidhoggrDuel_ProcessMessages(p);
    Obj_StepPosition(body);
    owner->base.animationFinished = PlayerCue_StepSequenceEnded(&p->drawable, &p->animation);
    if (p->projectedDisplay)
        height = ProjectedDisplay_GetHeight(p->projectedDisplay);
    else
        height = 0;
    p->drawable.position.x = body->position.x;
    p->drawable.position.y = body->position.y + height + 128;
    p->drawable.position.z = body->position.z;
    p->shadowPosition = p->drawable.position;
    if (NidhoggrDuel_TestFlags(owner, 0x20000)) {
        p->drawable.position.x +=
            NidhoggrDuel_Truncate12(gSineTable[(p->shakeAngle + 64) & 255] * (p->shake << 2));
        p->drawable.position.z +=
            NidhoggrDuel_Truncate12(gSineTable[p->shakeAngle] * (p->shake << 2));
    }
    if (p->reactionCooldown) {
        u32 angle;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        angle = *(u16 *)((gRandomIndex << 1) + (u32)gRandomTable);
        p->drawable.position.x +=
            NidhoggrDuel_Truncate12(gSineTable[(angle + 64) & 255] * (p->reactionCooldown << 2));
        p->drawable.position.z +=
            NidhoggrDuel_Truncate12(gSineTable[angle & 255] * (p->reactionCooldown << 2));
        p->reactionCooldown--;
    }
    SceneActors_UpdateTargetMetrics(owner);
    for (i = 0; i < p->targetCount; i++) {
        struct SceneActorBody *base = &owner->base.body;
        if (owner->base.playerPositions[i]) {
            s32 x = owner->base.playerPositions[i]->x - base->position.x;
            s32 z = owner->base.playerPositions[i]->z - base->position.z;
            owner->base.playerBearings[i] = Math_Atan2(x, z);
            owner->base.playerDistances[i] = x * x + z * z;
        }
    }
}

s32 NidhoggrDuelMinionPool_GetActiveCount(void *);
void SceneActors_ConfigureEffect(void *, s32, s32, s32);
void SceneActors_UpdateEffects(void *);

void NidhoggrDuel_EmitSpriteParticles(struct NidhoggrDuel *);
void Palette_InterpolateBanks(void *, const void *, const void *, s32, s32);

static inline void NidhoggrDuel_CopyPalette(const void *source, void *dest)
{
    CpuSet(source, dest, 0x04000008);
}
void NidhoggrDuel_UpdateCollidersAndPalette(struct NidhoggrDuel *p)
{
    struct NidhoggrDuel *base = p;
    struct SceneActorBody *transform = &p->base.body;
    struct ContactCollider *collider;
    if (NidhoggrDuelMinionPool_GetActiveCount(p->contactPool) > p->contactCountLimit) {
        NidhoggrDuelBurst_SetEnabled(p->contactBurst, 1);
        NidhoggrDuel_AddFlags(p, 4);
        p->attackCount = 0;
    } else {
        if ((!p->attackCount) && NidhoggrDuelBurst_GetEnabled(p->contactBurst)) {
            SceneActors_ConfigureEffect(p, 1, 0, 0);
            Sound_PlaySongChecked(0x54D);
        }
        NidhoggrDuelBurst_SetEnabled(base->contactBurst, 0);
        if (base->attackCount < base->attackLimit)
            base->attackCount++;
    }
    if (NidhoggrDuelBurst_GetEnabled(base->contactBurst))
        NidhoggrDuel_ClearFlags(p, 0x40);
    SceneActors_UpdateEffects(p);
    if (base->stun) {
        NidhoggrDuel_AddFlags(p, 4);
        base->stun--;
    }
    collider = &base->damageCollider;
    if (NidhoggrDuel_TestFlags(p, 4))
        collider->flags |= 4;
    else {
        ContactCollider_ClearFlags(collider, 4);
        Collider_SetPosition(collider, &base->drawable.position, 0);
        collider->direction = transform->direction;
    }
    collider = &base->bodyCollider;
    if (!(NidhoggrDuel_TestFlags(p, 8))) {
        Collider_SetPosition(collider, &base->drawable.position, 0);
        collider->direction = transform->direction;
        Collider_Refresh(collider);
    }
    if (NidhoggrDuel_TestFlags(p, 16)) {
        base->drawable.flags |= 1;
        CameraTracking_ClearRequests(&base->camera, 1);
        ContactCollider_ClearFlags(&base->damageCollider, 8);
    } else {
        base->drawable.flags &= ~1;
        if (p->base.locked)
            CameraTracking_ClearRequests(&base->camera, 1);
        else
            CameraTracking_SetRequests(&base->camera, 1);
        if (NidhoggrDuel_TestFlags(p, 32))
            ContactCollider_SetFlags(&base->damageCollider, 8);
        else
            ContactCollider_ClearFlags(&base->damageCollider, 8);
    }
    if (base->shake) {
        base->shake--;
        NidhoggrDuel_AddFlags(p, 0x20000);
    }
    if (base->flash > 0) {
        if (!(--base->flash))
            base->animData.palette = base->palette;
    } else {
        s32 zero = 0;
        u32 id = base->effectId;
        if (base->effectMode == 1) {
            s8 *amount = &base->effectVariant;
            if ((*amount) < (1 << base->effectDuration)) {
                u8 *src;
                u8 *dest;
                void *palette;
                (*amount)++;
                src = gPaletteBankData;
                dest = src + (id << 5);
                palette = base->palette;
                Palette_InterpolateBanks(palette, src, dest, *amount, base->effectDuration);
                base->animData.palette = palette;
            }
        } else if (base->effectMode == 2) {
            void *palette;
            s8 *amount = &base->effectVariant;
            if (*amount > 0) {
                u8 *src;
                u8 *dest;
                (*amount)--;
                src = gPaletteBankData;
                dest = src + (id << 5);
                palette = base->palette;
                Palette_InterpolateBanks(palette, src, dest, *amount, base->effectDuration);
                base->animData.palette = palette;
            } else {
                const u8 *src;
                *amount = 0;
                base->effectMode = 0;
                base->effectId = 1;
                src = gPaletteBankData + 0x2BA0;
                palette = base->palette;
                NidhoggrDuel_CopyPalette(src, palette);
                base->animData.palette = palette;
            }
        } else if (base->effectMode == 3) {
            u8 *src = gPaletteBankData;
            u8 *dest = src + (id << 5);
            void *palette = base->palette;
            s8 *amount = &base->effectVariant;
            Palette_InterpolateBanks(palette, src, dest, *amount, base->effectDuration);
            base->animData.palette = palette;
            if (!base->effectDirection) {
                (*amount)++;
                if (*amount > 31) {
                    *amount = 32;
                    base->effectDirection = 1;
                }
            } else {
                (*amount)--;
                if (*amount <= 0) {
                    *amount = 0;
                    base->effectDirection = zero;
                }
            }
        }
    }
    if (base->projectedDisplay)
        base->drawable.priority = 1;
    else
        base->drawable.priority = 2;
    if (!p->base.locked)
        CameraTracking_Update(&base->camera);
    if ((p->base.locked && base->messageParameter) && (!(p->base.effectTimer & 15)))
        NidhoggrDuel_EmitSpriteParticles(base);
    p->base.hitStatRewardFlags = 0;
    p->base.hitReactionFlags = 0;
    p->base.effectTimer++;
}

int NidhoggrDuel_Update(struct NidhoggrDuel *p)
{
    NidhoggrDuel_UpdateAnimationAndTargets(p);
    NidhoggrDuel_UpdateActionController(p);
    NidhoggrDuel_RunStateIfUnpaused((u32)p);
    NidhoggrDuel_UpdateCollidersAndPalette(p);
    if (p->phaseTimer <= 0xef)
        NidhoggrDuel_RequestLinkedActorState(p);
    else
        NidhoggrDuel_NotifyLinkedActorLatePhase(p);
    p->phaseTimer++;
    if (p->phaseTimer > 0x12b)
        p->phaseTimer = 0;
    return 0;
}

u32 NidhoggrDuel_Destroy(struct NidhoggrDuel *p)
{
    Collider_Remove(&p->damageCollider);
    NidhoggrDuel_RemoveSprite(p);
    SceneActors_Destroy(p);
    return 0;
}

void SceneActors_Register(void *, s32);
s32 SceneActors_Initialize(void *, u32, s32, void *, s32);
void SceneActors_SetHealthLimits(void *, s32, s32, s32);
void SceneActors_SetEventScripts(void *, s32, s32);
void SceneActors_SetDamageCallback(void *, void *, void *, s32);
void CameraFollow_Initialize(void *, void *, void *, u32);
void *NidhoggrDuelMinionPool_Create(s32, u32, s32, u32, u32);
void *NidhoggrDuelOrb_Create(const struct ContactPosition *, u32);

s32 NidhoggrDuel_Initialize(struct NidhoggrDuel *p, u32 ctx)
{
    u8 **bank;
    u32 off;
    struct NidhoggrDuel *actor = p;
    struct GridAttackPacked pk;

    s32 kind;
    s32 i;
    u32 count;
    u32 targetIndex;
    s32 health;
    u8 facing;
    s32 poolHealth;
    s32 poolValue;
    s32 poolResource;
    s32 orbitValue;
    struct ContactPosition *position;
    u8 *locked;
    u8 (**tryUpdate)(void *);
    u8 (**reset)(void *);
    struct SceneVec **positions;
    u32 *dst;
    const u8 *palette;

    kind = Script_GetKeywordValue(0x74, 3);
    if (kind != 3)
        return -1;
    SceneActors_Register(p, 3);
    p->base.locked = Script_GetKeywordValue(0x69, 0);
    count = Script_GetKeywordValue(0x50, 1);
    p->targetCount = count;
    targetIndex = 0;
    positions = p->base.playerPositions;
    locked = &p->base.locked;
    tryUpdate = &p->base.actionTryUpdate;
    reset = &p->base.actionReset;
    position = &p->base.body.position;
    if (targetIndex < count) {
        u32 targetCount = count;
        for (; targetIndex < targetCount; targetIndex++) {
            struct Player *player = gPlayers[targetIndex];
            if (player) {
                actor->base.players[targetIndex] = player;
                positions[targetIndex] = &player->position;
            } else {
                actor->base.players[targetIndex] = 0;
                positions[targetIndex] = 0;
            }
        }
    }

    if (Script_SeekToKeyword(0x70)) {
        pk.x = Script_GetValue();
        pk.y = Script_GetValue();
        pk.z = Script_GetValue();
        facing = (Script_GetValue() << 5) + 0xA0;
    } else {
        pk.x = gGameState->positionX;
        pk.y = gGameState->positionY;
        pk.z = gGameState->positionZ;
        facing = 0x40;
    }

    if (Script_SeekToKeyword(0x73)) {
        health = Script_GetValue();
        p->bodyMode = Script_GetValue();
        p->threshold = Script_GetValue();
        p->attackLimit = Script_GetValue();
        p->contactCountLimit = Script_GetValue();
    } else {
        health = 1000;
        p->bodyMode = 20;
        p->threshold = 60;
        p->attackLimit = 300;
        p->contactCountLimit = 2;
    }
    p->attackCount = p->attackLimit;

    if (Script_SeekToKeyword(0x61)) {
        p->attackPower = Script_GetValue();
        p->attackKind = Script_GetValue();
        p->attackParameter = Script_GetValue();
        orbitValue = Script_GetValue();
        p->projectileDamage = Script_GetValue();
        p->targetAttackParameter = Script_GetValue();
        p->attackRecovery = Script_GetValue();
        p->lowHealthAttackRecovery = Script_GetValue();
        poolHealth = Script_GetValue();
        poolValue = Script_GetValue();
        poolResource = Script_GetValue();
    } else {
        p->attackPower = 50;
        p->attackKind = 50;
        p->attackParameter = 60;
        orbitValue = 100;
        p->projectileDamage = 40;
        p->targetAttackParameter = 120;
        p->attackRecovery = 60;
        p->lowHealthAttackRecovery = 30;
        poolHealth = 120;
        poolValue = 20;
        poolResource = 50;
    }

    SceneActors_Initialize(actor, ctx, kind, &pk, facing);
    AnimData_Load(&p->animData, 0x4147);
    Sprite_Init(&p->drawable, &p->animData, 1);
    p->drawable.flags &= ~1;
    p->drawable.position = *(struct ContactPosition *)&pk;
    p->drawable.priority = 1;
    p->resource = ScriptProc_Start(0x922E, 0xC5E2);
    Anim_SetSequence(&p->animation, p->resource, 2, 0, 0);

    if (*locked) {
        switch (Script_GetKeywordValue(0x44, 0)) {
            case 0:
                SceneActorState_StartAction((struct StateActor *)actor, 2, 0, 1);
                NidhoggrDuel_SetState(actor, (void *)NidhoggrDuel_UpdateIdleState, 10);
                break;
            case 1:
                SceneActorState_StartAction((struct StateActor *)actor, 2, 0, 0);
                NidhoggrDuel_SetState(actor, (void *)NidhoggrDuel_UpdateHiddenState, 9);
                break;
            case 2:
                SceneActorState_StartAction((struct StateActor *)actor, 2, 0, 4);
                NidhoggrDuel_SetState(actor, (void *)NidhoggrDuel_UpdateAlternateIdleState, 13);
                break;
            case 3:
                SceneActorState_StartAction((struct StateActor *)actor, 2, 0, 3);
                NidhoggrDuel_SetState(actor, (void *)NidhoggrDuel_UpdateAnimationElevenState, 12);
                break;
        }
    } else {
        NidhoggrDuel_BeginIdleWait(p, 90);
        NidhoggrDuel_SetState(actor, (void *)NidhoggrDuel_UpdateIdle, 1);
    }

    *tryUpdate = (void *)NidhoggrDuel_ApplyPendingDamage;
    *reset = (void *)NidhoggrDuel_ApplyRequestedState;
    SceneActors_SetHealthLimits(actor, health, health, p->bodyMode);
    NidhoggrDuel_InitBodyCollider(p);
    NidhoggrDuel_InitDamageCollider(p, p->bodyMode);

    if (Script_SeekToKeyword(0x63)) {
        s32 first = Script_GetValue();
        s32 second = Script_GetValue();
        SceneActors_SetEventScripts(actor, first, second);
        ctx = Script_GetValue();
    } else {
        SceneActors_SetEventScripts(actor, 0, 0);
        ctx = 0;
    }

    if (Script_SeekToKeyword(0x41)) {
        for (i = 0; i <= 3 && Script_GetPc() != 0; i++)
            actor->base.eventArguments[i] = Script_GetValue();
    }

    p->contactReward = Script_GetKeywordValue(0x53, 0);

    bank = &gPaletteBankData;
    dst = (u32 *)p->palette;
    off = 0x2BA0;
    for (i = 0; i < 16; i++) {
        palette = *bank + off;
        CpuSet(palette, dst, 0x04000008);
        dst += 8;
        off += 0x20;
    }
    palette = gPaletteBankData + 0x3240;
    for (dst = (u32 *)p->normalDamageGraphics, i = 15; i >= 0; dst += 8, i--) {
        CpuSet(palette, dst, 0x04000008);
    }
    palette = gPaletteBankData + 0x3240;
    dst = (u32 *)p->specialDamageGraphics;
    for (i = 0; i < 16; i++) {
        CpuSet(palette, dst, 0x04000008);
        dst += 8;
    }

    p->animData.palette = p->palette;
    p->effectMode = 0;
    p->effectId = 0x15D;
    p->effectVariant = 0;
    p->effectDuration = 5;

    p->shadowPosition = p->drawable.position;
    CameraFollow_Initialize(&p->camera, positions[0], &p->shadowPosition, 1);
    CameraTracking_SetRange(&p->camera, 0, 0x8C);

    SceneActors_SetDamageCallback(actor, &p->damageCollider, NidhoggrDuel_OnDamage, 0);
    if (Script_GetKeywordValue(0x43, 1))
        p->projectedDisplay = ProjectedDisplay_Create(position);
    else
        p->projectedDisplay = 0;

    p->contactPool =
        NidhoggrDuelMinionPool_Create(poolHealth, poolValue, poolResource, ctx, p->contactReward);
    p->orbitContact = NidhoggrDuelOrb_Create(position, orbitValue);
    p->contactBurst = NidhoggrDuelBurst_Create(&p->drawable.position);
    p->linkedActorId = Script_GetKeywordValue(0x54, 0);
    p->linkedActorPhase = 0;
    p->phaseTimer = 0;
    return 0;
}

struct NidhoggrDuel *NidhoggrDuel_Create(u32 a)
{
    struct NidhoggrDuel *p;
    p = SceneActors_GetBySlot(Script_GetKeywordValue(0x74, 3));
    if (p != 0)
        return p;
    p = Task_Create(8, 0x924);
    if (p != 0) {
        Task_SetCallbacks(p, (void (*)(void *))NidhoggrDuel_Update,
                          (void (*)(void *))NidhoggrDuel_Destroy);
        if (NidhoggrDuel_Initialize(p, a) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}
