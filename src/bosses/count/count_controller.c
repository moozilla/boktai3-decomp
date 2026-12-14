#include "global.h"
#include "link/wireless/wireless_equipment.h"
#include "scene/actor/scene_event_state.h"
#include "bosses/count/count.h"
#include "bosses/count/count_graphics.h"
#include "scene/collision/contact_actor.h"
#include "engine/video/render.h"
#include "engine/engine_globals.h"
#include "player/player.h"
#include "player/player_slot_status.h"
#include "engine/ram.h"
#include "debug.h"
#include "engine/math/hit_spark_random.h"
#include "bosses/state_actor_action_entry.h"
#include "scene/collision/contact_position.h"
#include "scene/collision/contact_reaction_vector_layout.h"
#include "scene/collision/packed_contact_vector.h"
#include "scene/actor/scene_event_types.h"
// Returns the index of the first tracked player whose x/z lies inside the min/max box or -1
// Spawns four randomly offset scene particles in front of the actor depending on facing; called by CountMove_Grab
// Spawns a SparkParticle burst above the actor with random angle, count and speed (big or facing-offset small); used by CountMove_HitSway and the
// Emits eight ImpactBurst bursts around a position from an offset table and launches transient sprites outward from the center
// Damage callback installed by Count_Initialize: by hit kind shows damage numbers and starts shrinking reaction (0), knockback (2) or the death reaction
// Phase handler (animation 6): checks a box ahead of the actor for an ungrabbed player, tracks it and enters phase 6; otherwise moves to phase 5 when ou
// Phase handler: waits for the action to finish then enters phase 8 if the tracked player escaped else phase 7

int Count_GetPaletteBank(struct StateActor *p)
{
    // concession-ok(duplicate-branches): every lock state names resource 0x335; the ROM still loads it
    switch (p->locked) {
        case 0:
        case 1:
            return 0x335;
        default:
            return 0x335;
    }
}

s32 Count_GetDefaultPaletteBank(void)
{
    return 0x335;
}

int Count_GetPaletteBank(struct StateActor *);

void CpuSet(const void *, void *, u32);

static inline void Count_SelectPalette(struct Count *count, s32 bank)
{
    if (bank == 0)
        count->animation.palette = (u16 *)count->paletteNormal;
    else if (bank == 1)
        count->animation.palette = (u16 *)count->paletteSpecial;
    else {
        CpuSet(gPaletteBankData + bank * 32, count->paletteDefault, 0x04000008);
        count->animation.palette = (u16 *)count->paletteDefault;
    }
}

void Count_ResetPaletteBlend(struct Count *count)
{
    if (count->blend.mode) {
        count->blend.amount = 0;
        count->blend.mode = 0;
        count->blend.resource = Count_GetPaletteBank((struct StateActor *)count);
        Count_SelectPalette(
            count, Count_GetPaletteBank((struct StateActor *)count));
    }
}
void Collision_CalculateDamageResponse(void *, void *);
void PlayerStats_AddContactHundredths(void *, void *, s32);
void Sound_PlaySongChecked(u32);
void DamageNumberDisplay_Show(void *, u32, u32, void *, void *, u32);
s32 Math_Atan2(s32, s32);
s32 WirelessGame_TryAddCyclingItem(void *);
void WirelessGame_AddItem(void *, s32);

void Count_OnHit(struct ContactCollider *source,
                                        struct ContactCollider *contact, void *owner)
{
    struct Count *count = owner;
    struct Count *victim = owner;
    struct SceneActorBody *body = &count->base.body;
    u32 mode;
    u32 flags;
    struct ContactReactionVector size;
    if (count->invulnerableFrames)
        return;
    mode = gPlayers[0]->actionMode;
    Collision_CalculateDamageResponse(source, contact);
    if (count->fightKind == 1 && mode != 2)
        contact->cost = 0;
    if (!(gEngineFlags & 0x1000))
        PlayerStats_AddContactHundredths(source, contact, count->contactStatHundredths);
    count->pendingDamage = contact->cost;
    if (contact->cost == 0) {
        Sound_PlaySongChecked(0x211);
        count->paletteRestoreTimer = 10;
        count->animation.palette = (u16 *)count->paletteNormal;
        size.x = 16;
        size.y = 0;
        size.z = 16;
        DamageNumberDisplay_Show(contact, contact->cost, 0, &body->position, &size, 1);
    }
    if (ContactCollider_TestFlags(source, 0x100))
        count->hitAngle = source->direction;
    else
        count->hitAngle = Math_Atan2(contact->x - source->x, contact->z - source->z);
    flags = source->statRewardFlags;
    victim->base.hitStatRewardFlags = flags;
    flags = source->reactionFlags;
    victim->base.hitReactionFlags = flags;
    count->invulnerableFrames = source->responseValue;
    PlayerStats_AddContactHundredths(source, contact, victim->base.contactHundredths);
    if (count->pendingDamage > 0 && ContactCollider_TestReactionFlags(source, 1))
        count->pendingSpecialHit = 1;
    if (!(gEngineFlags & 0x1000))
        return;
    if (mode == 1 || mode == 2) {
        if (WirelessGame_TryAddCyclingItem(&contact->position) && (contact->costFlags & 8))
            WirelessGame_AddItem(&contact->position, 0);
        return;
    }
    if (contact->costFlags & 8)
        WirelessGame_AddItem(&contact->position, 0);
    if (!ContactCollider_TestReactionFlags(source, 0x800000))
        return;
    switch (WirelessGame_EquipmentEffectIndex(gGameState)) {
        case 0:
            WirelessGame_AddItem(&contact->position, 2);
            break;
        case 1:
            WirelessGame_AddItem(&contact->position, 1);
            break;
        case 2:
            WirelessGame_AddItem(&contact->position, 3);
            break;
        case 3:
            WirelessGame_AddItem(&contact->position, 2);
            WirelessGame_AddItem(&contact->position, 1);
            break;
        case 4:
            WirelessGame_AddItem(&contact->position, 2);
            WirelessGame_AddItem(&contact->position, 3);
            break;
        case 5:
            WirelessGame_AddItem(&contact->position, 2);
            WirelessGame_AddItem(&contact->position, 1);
            WirelessGame_AddItem(&contact->position, 3);
            break;
    }
}
void Count_OnAttackContact(void)
{
}

typedef struct ContactPosition Vec;

void Count_OnAttackContact(void);

void Count_InitAttackCollider(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    Vec scale, rotation;
    void *drawable = p->bodyDrawable;
    int flags;
    scale.x = 0x40;
    scale.y = 0x80;
    scale.z = 0x40;
    rotation.x = 0;
    rotation.y = 0x80;
    rotation.z = 0;
    Collider_Init(drawable, 0, 0x2001, 0, 16, &scale, &rotation);
    Collider_SetPosition(drawable, &p->worldPosition, 0);
    Collider_SetCallback(drawable, Count_OnAttackContact, p);
    if (gEngineFlags & 0x1000)
        flags = 0x40800;
    else
        flags = 0;
    Collider_SetAttackProperties(drawable, count->attackWidth0,
                                 count->attackHeight0, 0, flags,
                                 count->attackDepth0);
}
void Count_OnHit(struct ContactCollider *, struct ContactCollider *, void *);

void Count_InitHitCollider(struct StateActor *p, int resource)
{
    Vec scale, rotation;
    void *drawable = p->overlayDrawable;
    scale.x = 0x60;
    scale.y = 0x80;
    scale.z = 0x60;
    rotation.x = 0;
    rotation.y = 0x80;
    rotation.z = 0;
    Collider_Init(drawable, 0, 0x5101, 0, 16, &scale, &rotation);
    Collider_SetPosition(drawable, &p->worldPosition, 0);
    Collider_SetCallback(drawable, Count_OnHit, p);
    Collider_SetBodyProperties(drawable, resource, 0x802, 1);
    Collider_Refresh(drawable);
}

void Count_UpdateAttackColliderSize(struct Count *count)
{
    struct ContactCollider *drawable = &count->attackCollider;
    if (SceneActorState_TestFlags((struct StateActor *)count, 0x40000))
        count->attackColliderFloating = 1;
    else
        count->attackColliderFloating = 0;
    if (count->attackColliderFloating != count->previousAttackColliderFloating) {
        switch (count->attackColliderFloating) {
            case 0:
                Collider_SetAttackProperties(drawable, count->attackWidth0,
                                             count->attackHeight0, 0, 0,
                                             count->attackDepth0);
                break;
            case 1:
                Collider_SetAttackProperties(drawable, count->attackWidth1,
                                             count->attackHeight1, 0, 0x60000,
                                             count->attackDepth1);
                break;
        }
        count->previousAttackColliderFloating = count->attackColliderFloating;
    }
}

void Count_UpdateHover(struct Count *count)
{
    count->hoverHeight += count->hoverStep;
    if (count->hoverStep > 0) {
        if (count->hoverHeight >= count->hoverMax) {
            count->hoverHeight = count->hoverMax;
            count->hoverStep = -32;
        }
    } else {
        if (count->hoverHeight <= count->hoverMin) {
            count->hoverHeight = count->hoverMin;
            count->hoverStep = 32;
        }
    }
}

/* Sunlight on the Count: 4 during a solar effect, else the sun level when an area effect
 * covers him, else 0. Count_ApplyPendingDamage burns him by it. */
s32 Count_GetSunlight(struct StateActor *p)
{
    s32 sunlight;
    if (gPlayerEffectPendingCount != 0) {
        sunlight = 4;
    } else if (AreaEffect_IsPositionCovered(&p->target) == 0) {
        sunlight = 0;
    } else {
        sunlight = gGameState->sunLevel;
    }
    return sunlight;
}

/* Request `move`, which needs him in the air: when he stands, rise first. */
void Count_RequestFloatingMove(struct StateActor *p, u32 move)
{
    if (((struct Count *)p)->floating == 0)
        move = COUNT_MOVE_RISE_OR_LAND;
    p->actionAnimation = move;
}

/* Request `move`, which needs him on the ground: when he floats, land first. */
void Count_RequestGroundMove(struct StateActor *p, u32 move)
{
    if (((struct Count *)p)->floating == 1)
        move = COUNT_MOVE_RISE_OR_LAND;
    p->actionAnimation = move;
}

void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);

void Count_ReappearAt(struct StateActorPos *position)
{
    struct StateActor *p = SceneActors_GetBySlot(0);
    if (p) {
        struct Count *count = (struct Count *)p;
        int sequence;
        SceneActorState_StartAction(p, COUNT_MODE_AI, 0, COUNT_AI_REAPPEAR);
        p->target = *position;
        SceneActors_SetFacing(p, p->requestedAngle);
        sequence = (count->formFlags & COUNT_FORM_GUARDED) ? 24 : 62;
        SceneActors_StartDirectionalAnimation(p, &count->animation, &count->animationResource,
                                              sequence, 1, 1, 6);
        Sound_PlaySongChecked(839);
        Sound_PlaySongChecked(1335);
    }
}
void ContactActorPool_RequestClear(struct ContactActorPool *);

void Count_RequestContactPoolClear(void)
{
    struct Count *count = (struct Count *)SceneActors_GetBySlot(0);
    if (count && count->contactPool)
        ContactActorPool_RequestClear(count->contactPool);
}
void Count_RequestContactPoolClear(void);

void Count_QueueDamage(int amount)
{
    struct StateActor *p;
    struct Count *count;
    int remaining, diff;
    if (amount <= 0)
        return;
    p = SceneActors_GetBySlot(0);
    if (!p)
        return;
    count = (struct Count *)p;
    count->queuedDamage += amount;
    remaining = p->health - count->queuedDamage;
    if (remaining > 1) {
        diff = remaining - count->healthAtContactPool;
        if (diff < 0)
            diff = -diff;
        if (diff < 50)
            return;
    }
    Count_RequestContactPoolClear();
}
void Count_QueueHeal(int amount)
{
    struct Count *count;
    if (amount > 0) {
        count = (struct Count *)SceneActors_GetBySlot(0);
        if (count)
            count->queuedHeal += amount;
    }
}
// confidence=low: index of the first of the count tracked positions at 0x110 that lies inside
// the box min..max on x and z, or -1.
static inline s32 Count_GetPlayerPosition(struct Count *count, s32 index,
                                                       struct ContactPosition **out)
{
    *out = count->base.playerPositions[index];
    return *out != NULL;
}

s32 Count_FindPlayerInBox(void *owner, s32 count, struct ContactPosition *min,
                                struct ContactPosition *max)
{
    struct Count *actor = owner;
    s32 i;
    for (i = 0; i < count; i++) {
        struct ContactPosition *pos;
        Count_GetPlayerPosition(actor, i, &pos);
        if (pos) {
            s32 inside;
            if (pos->x >= min->x && pos->x <= max->x && pos->z >= min->z && pos->z <= max->z)
                inside = 1;
            else
                inside = 0;
            if (inside)
                return i;
        }
    }
    return -1;
}
typedef struct ParticleOffset {
    s16 x, y, z, pad;
} ParticleOffset;
s32 SceneParticle_CreateParticles(const void *anchor, const ParticleOffset *offset,
                                  const void *range, const void *jitter, s32 count, u32 priority);

// confidence=low: emits four particles from the body position around a facing-dependent
// center, each offset by a random -64..63 in x and z.
void Count_SpawnGrabParticles(void *owner)
{
    struct StateActor *p = owner;
    struct SceneActorBody *body = &((struct Count *)owner)->base.body;
    ParticleOffset center;
    ParticleOffset offset;
    s32 i;
    if (p->animationFacing4 <= 1) {
        center.x = 0x40;
        center.y = 0xc8;
        center.z = -0x80;
    } else {
        center.x = -0x80;
        center.y = 0xc8;
        center.z = 0x40;
    }
    for (i = 0; i < 4; i++) {
        const u16 *table = gRandomTable;
        u16 index = (gRandomIndex + 1) & 1023;
        u16 random = table[index];
        offset.x = (random & 0x7F) + center.x - 0x40;
        offset.y = center.y;
        index = (index + 1) & 1023;
        gRandomIndex = index;
        random = table[index];
        offset.z = (random & 0x7F) + center.z - 0x40;
        table = NULL;
        SceneParticle_CreateParticles(&body->position, &offset, table, table, 1, 1);
    }
}
// confidence=low: five sparks 300 units above the actor; the large burst for big, otherwise a
// smaller one shifted by the facing kept at 0xA8.
void Count_SpawnSparkBurst(void *owner, s32 big)
{
    struct StateActor *p = owner;
    struct ContactPosition pos;
    struct PackedContactVector size;
    s32 angle, count, speed;
    u32 angleIndex, countIndex, speedIndex;
    const u16 *table;
    struct ContactPosition *at = &pos;
    pos = *(struct ContactPosition *)&p->worldPosition;
    at->y += 300;
    if (big) {
        size.x = 164;
        size.y = 32;
        size.z = 164;
    } else {
        switch (p->animationFacing4) {
            case 1:
                pos.x -= 0x80;
                break;
            case 2:
                at->z -= 0x80;
                break;
        }
        size.x = 128;
        size.y = 16;
        size.z = 128;
    }
    table = gRandomTable;
    angleIndex = (gRandomIndex + 1) & 1023;
    angle = (u8)table[angleIndex];
    countIndex = (angleIndex + 1) & 1023;
    count = (table[countIndex] % 4) + 2;
    speedIndex = (countIndex + 1) & 1023;
    gRandomIndex = speedIndex;
    speed = (table[speedIndex] % 4) + 20;
    SparkParticle_Spawn(&pos, 5, &size, angle, count, speed, 0, 2);
}
typedef struct PackedContactVector BurstVec;
static BurstVec sCountBurstOffsets[8] = {
    {-64, 450, 64, 0}, {64, 450, -64, 0}, {-80, 350, 80, 0}, {80, 350, -80, 0},
    {-48, 200, 48, 0}, {48, 200, -48, 0}, {-54, 50, 54, 0},  {54, 50, -54, 0},
};
u16 Sqrt(u32);
s32 Div(s32, s32);
void ImpactBurst_EmitBurst(void *, s32, s32, s32, s32, s32, s32, s32);
void TransientSpriteEffects_Spawn(int, int, void *, void *, int, int);

/* Emit particles away from a point above the center of the burst. */
static inline void BurstNormalize(BurstVec *v, s32 speed)
{
    u16 len = Sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len) {
        v->x = Div(v->x * speed, len);
        v->y = Div(v->y * speed, len);
        v->z = Div(v->z * speed, len);
    }
}

static inline s32 BurstRandom(const u16 *table)
{
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    return table[index];
}

void Count_SpawnRadialBurst(BurstVec *p)
{
    BurstVec center = *p;
    s32 i;
    BurstVec pos, vel;
    center.y += 0xc8;
    for (i = 0; i < 8; i++) {
        void *data = gRandomTable;
        pos.x = (s16)(p->x + sCountBurstOffsets[i].x - 16) + (BurstRandom(data) & 0x1f);
        pos.y = (s16)(p->y + sCountBurstOffsets[i].y - 16) + (BurstRandom(data) & 0x1f);
        pos.z = (s16)(p->z + sCountBurstOffsets[i].z - 16) + (BurstRandom(data) & 0x1f);
        data = &pos;
        ImpactBurst_EmitBurst(data, 1, 0, 0x40, 0xc, 0xc, 4, 4);
        vel.x = pos.x - center.x;
        vel.y = pos.y - center.y;
        vel.z = pos.z - center.z;
        BurstNormalize(&vel, 5);
        TransientSpriteEffects_Spawn(2, 0, &pos, &vel, 0x20, 0x100);
    }
}

void Count_SpawnAmbientParticles(struct StateActor *p)
{
    struct AnimSprite *animation = &((struct Count *)p)->animation;
    struct PackedContactVector size;
    int i;
    for (i = 0; i < 2; i++) {
        u32 angle, count, speed;
        u32 angleIndex, countIndex, speedIndex;
        u32 table;
        size.x = 164;
        size.y = 16;
        size.z = 164;
        table = (u32)gRandomTable;
        angleIndex = HitSpark_NextIndex(gRandomIndex, 1023);
        angle = (u8)HitSpark_Sample(table, angleIndex);
        countIndex = HitSpark_NextIndex(angleIndex, 1023);
        count = (HitSpark_Sample(table, countIndex) % 4) + 2;
        speedIndex = HitSpark_NextIndex(countIndex, 1023);
        gRandomIndex = speedIndex;
        speed = (HitSpark_Sample(table, speedIndex) % 4) + 20;
        table = 3;
        SparkParticle_Spawn(&animation->position, table, &size, angle, count, speed, 2, 2);
    }
}
void Count_StopBackgroundFlash(struct Count *count)
{
    BackgroundFlash_BeginDisappearance(count->backgroundFlash);
    count->flashTimer = 0;
}
void CountMove_HitShrink(void *, int);
void CountMove_HitKnockback(void *, int);
void CountMove_Defeat(void *, int);
void WirelessGame_AddItem(void *, s32);

// confidence=low: damage handler: 0 shows the damage number and starts the shrinking reaction
// (wireless games may award an item when hit from the front), 2 starts a knockback, 1 a death.
s32 Count_OnDamage(struct StateActor *p, s32 kind, s32 damage)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;
    s32 result = 1;
    switch (kind) {
        case 0: {
            s32 shown = damage;
            if (count->fightKind == 1 && gPlayers[0]->actionMode != PLAYER_MODE_SOL_TRANCE) {
                shown = 0;
                result = 0;
            }
            if (damage > 0) {
                struct ContactReactionVector size;
                size.x = 0x20;
                size.y = 0;
                size.z = 0x20;
                DamageNumberDisplay_Show(&count->hitCollider, shown, 0, &body->position, &size,
                                         1);
            }
            if (SceneActorState_TestFlags(p, 0x100000))
                Count_StopBackgroundFlash(count);
            SceneActorState_StartAction(p, COUNT_MODE_REACTION, 0, COUNT_REACTION_SHRINK);
            SceneActorState_EnterAction(p, CountMove_HitShrink, COUNT_MOVE_HIT_SHRINK);
            if (gEngineFlags & 0x1000) {
                if (WirelessGame_TryAddCyclingItem(&body->position)) {
                    s32 difference = count->hitCollider.direction -
                                     Math_Atan2(body->position.x - gGameState->positionX,
                                                body->position.z - gGameState->positionZ);
                    if (difference < 0)
                        difference = -difference;
                    if (difference <= 0x20)
                        WirelessGame_AddItem(&body->position, 0);
                }
            }
            break;
        }
        case 2:
            SceneActorState_StartAction(p, COUNT_MODE_REACTION, 0, COUNT_REACTION_KNOCKBACK);
            SceneActorState_EnterAction(p, CountMove_HitKnockback, COUNT_MOVE_HIT_KNOCKBACK);
            count->hitAngle = body->direction + 0x80;
            break;
        case 1:
            count->hitAngle = count->base.players[0]->body.direction;
            SceneActorState_SetFlags(p, 2);
            SceneActorState_StartAction(p, COUNT_MODE_REACTION, 0, COUNT_REACTION_DEFEAT);
            SceneActorState_EnterAction(p, CountMove_Defeat, COUNT_MOVE_DEFEAT);
            break;
    }
    return result;
}
void Count_StepPattern(struct StateActor *p, const u8 *tbl)
{
    struct Count *count = (struct Count *)p;
    count->previousPatternStep = count->patternStep;
    count->patternStep =
        *(tbl + count->patternRow * 8 + count->patternColumn);
    count->patternColumn++;
    if (count->patternColumn > 7)
        count->patternColumn = 0;
}
static u8 sCountPatternKind0[] = {
    0, 0, 2, 2, 1, 0, 1, 4, 1, 1, 4, 0, 0, 2, 2, 0, 0, 1, 2, 2, 1, 0, 4, 1, 0, 0, 2, 2, 1, 1, 4, 0,
};
static u8 sCountPatternKind1[] = {
    0, 0, 2, 2, 1, 0, 1, 3, 1, 1, 3, 0, 0, 2, 2, 0, 0, 1, 2, 2, 1, 0, 3, 1, 0, 0, 2, 2, 1, 1, 3, 0,
};
static u8 sCountPatternKind2[] = {
    0, 0, 2, 2, 1, 0, 1, 4, 1, 1, 4, 0, 0, 2, 2, 0, 0, 1, 2, 2, 1, 0, 4, 1, 0, 0, 2, 2, 1, 1, 4, 0,
};
static u8 sCountPatternKind3[] = {
    0, 2, 2, 6, 1, 2, 2, 5, 2, 6, 2, 5, 2, 6, 2, 0, 2, 5, 2, 2, 6, 0, 2, 1, 6, 2, 5, 0, 2, 2, 1, 2,
};

void Count_StepPattern(struct StateActor *p, const u8 *tbl);

int Count_StepPatternForFight(struct StateActor *p)
{
    switch (((struct Count *)p)->fightKind) {
        case 0:
            Count_StepPattern(p, sCountPatternKind0);
            return 1;
        case 1:
            Count_StepPattern(p, sCountPatternKind1);
            return 1;
        case 2:
            Count_StepPattern(p, sCountPatternKind2);
            return 1;
        case 3:
            Count_StepPattern(p, sCountPatternKind3);
            return 1;
    }
    return 0;
}
// confidence=low: chooses the next action phase from the reaction kind and flash state.
static inline s32 Count_GetHealthRatio(const struct StateActor *actor)
{
    s32 ratio = actor->healthRatio;
    return ratio;
}

void Count_SelectAttack(struct Count *count)
{
    struct StateActor *state = (struct StateActor *)count;
    if (count->fightKind == 3) {
        if (count->flashRequest) {
            SceneActorState_EnterPhase(state, COUNT_AI_FLASH);
            return;
        }
    } else {
        if (count->flashRequest == 3)
            Count_StopBackgroundFlash(count);
        else if (count->flashRequest) {
            SceneActorState_EnterPhase(state, COUNT_AI_FLASH);
            return;
        }
    }
    switch (count->patternStep) {
        case 0:
            SceneActorState_EnterPhase(state, COUNT_AI_BAT_SHOT);
            return;
        case 1:
            SceneActorState_EnterPhase(state, COUNT_AI_IMPACT_HAZARD);
            return;
        case 2:
            if (count->fightKind != 3 && Count_GetHealthRatio(state) <= 63)
                count->grabEnabled = 1;
            else
                count->grabEnabled = 0;
            SceneActorState_EnterPhase(state, COUNT_AI_DRAW_BACK);
            return;
        case 3:
            SceneActorState_EnterPhase(state, COUNT_AI_VANISH_INTO_SWARM);
            return;
        case 4:
            if (Count_GetHealthRatio(state) <= 63)
                SceneActorState_EnterPhase(state, COUNT_AI_FLASH);
            else
                SceneActorState_EnterPhase(state, COUNT_AI_VANISH_INTO_SWARM);
            return;
        case 5:
            SceneActorState_EnterPhase(state, COUNT_AI_ROUTE_SHOT);
            return;
        case 6:
            SceneActorState_EnterPhase(state, COUNT_AI_TRAVEL_SHOT);
            return;
    }
}
// confidence=low: reaction-kind selector controls the far-point mode and motion timer.
void Path_SnapToRandomFarPoint(void *, void *, u32, u32);
void Count_PickGlideTarget(struct Count *count,
                                          struct ContactPosition *position)
{
    struct SceneActorBody *body = &count->base.body;
    switch (count->patternStep) {
        case 0:
            Path_SnapToRandomFarPoint(position, &body->position, 0, 65536);
            count->approachFrames = 64;
            return;
        case 1:
            Path_SnapToRandomFarPoint(position, &body->position, 2, 65536);
            count->approachFrames = 64;
            return;
        case 2:
            Path_SnapToRandomFarPoint(position, &body->position, 1, 65536);
            count->approachFrames = 32;
            return;
        case 3:
            Path_SnapToRandomFarPoint(position, &body->position, 3, 65536);
            count->approachFrames = 64;
            return;
        case 4:
            Path_SnapToRandomFarPoint(position, &body->position, 3, 65536);
            count->approachFrames = 64;
            return;
        case 5:
            Path_SnapToRandomFarPoint(position, &body->position, 3, 65536);
            count->approachFrames = 64;
            return;
        case 6:
            Path_SnapToRandomFarPoint(position, &body->position, 2, 65536);
            count->approachFrames = 64;
            return;
        default:
            *position = *(struct ContactPosition *)&((struct StateActor *)count)->target;
            break;
    }
    count->approachFrames = 64;
}
/* Scene commands set actor states, positions, graphics variants and background flashes. */

void Count_DispatchCommands(struct StateActor *p)
{
    struct Count *actor = (struct Count *)p;
    struct SceneEventReceiver *receiver = (struct SceneEventReceiver *)p->receiver2;
    s32 i;

    i = 0;
    if (i < receiver->count[gSceneEventDispatchState->phase])
        do {
            const struct SceneEventDispatchState *dispatch = gSceneEventDispatchState;
            struct CountCommand *command =
                (struct CountCommand *)receiver->pending[dispatch->phase][i];
            SceneMessages_SetPendingTrigger(receiver, command);
            switch (command->kind) {
                case 0:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_ABSENT);
                    break;
                case 1:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_FACE_PLAYER);
                    break;
                case 3:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_FACE_PLAYER_8);
                    break;
                case 4:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_RISE_OR_LAND);
                    break;
                case 5:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_TURN);
                    break;
                case 6:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_TURN_8);
                    break;
                case 7:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_SHAKE_CONTRACT);
                    break;
                case 8:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_SHAKE_EXPAND);
                    break;
                case 10:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_ANCHORED);
                    break;
                case 11:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_UNMIRRORED);
                    break;
                case 12:
                    actor->snapPosition.x = command->arguments[0];
                    actor->snapPosition.y = command->arguments[1];
                    actor->snapPosition.z = command->arguments[2];
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_DASH);
                    break;
                case 19:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_REST_POSE);
                    break;
                case 20:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_RELEASE_POSE);
                    break;
                case 21:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_SPECIAL_POSE);
                    break;
                case 23:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_FLASH_WINDUP);
                    break;
                case 24:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_FLASH_ALTERNATING);
                    break;
                case 25:
                    if (command->arguments[0])
                        Count_StopBackgroundFlash(actor);
                    else if (command->arguments[1])
                        BackgroundFlash_BeginAlternating(actor->backgroundFlash);
                    else
                        BackgroundFlash_BeginAppearance(actor->backgroundFlash);
                    break;
                case 13:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_VANISH);
                    break;
                case 14:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_REAPPEAR);
                    break;
                case 22:
                    p->targetPosition.x = command->arguments[0];
                    p->targetPosition.y = command->arguments[1];
                    p->targetPosition.z = command->arguments[2];
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_HAZARD_ATTACK);
                    break;
                case 18:
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_BLINK);
                    break;
                case 15:
                    if (command->arguments[0] == 0) {
                        actor->blend.amount = 0;
                        actor->blend.mode = 0;
                        actor->blend.resource =
                            Count_GetPaletteBank((struct StateActor *)actor);
                        Count_SelectPalette(
                            actor, Count_GetPaletteBank((struct StateActor *)actor));
                    } else if (command->arguments[1] == 0) {
                        Count_StartPaletteBlend(actor, 3, 0x338, 5);
                    } else {
                        Count_StartPaletteBlend(actor, 3, 0x33A, 5);
                    }
                    Trigger_ConsumePending(p->receiver2, 1);
                    break;
                case 16:
                    if (command->arguments[0] == 0)
                        Count_StartPaletteBlend(actor, 1, 0x335, 5);
                    else if (command->arguments[1] == 0)
                        Count_StartPaletteBlend(actor, 2, 0x338, 5);
                    else
                        Count_StartPaletteBlend(actor, 2, 0x33A, 5);
                    Trigger_ConsumePending(p->receiver2, 1);
                    break;
                case 9:
                    SceneActors_ConfigureEffect(p, command->arguments[0], 0xB4, 0xB4);
                    Trigger_ConsumePending(p->receiver2, 1);
                    break;
                case 17:
                    actor->ambientParticles = command->arguments[0];
                    Trigger_ConsumePending(p->receiver2, 1);
                    break;
                case 2:
                    p->target.x = command->arguments[0];
                    p->target.y = command->arguments[1];
                    p->target.z = command->arguments[2];
                    actor->animation.position.x = p->target.x;
                    actor->animation.position.y = p->target.y + actor->hoverHeight;
                    actor->animation.position.z = p->target.z;
                    Trigger_ConsumePending(p->receiver2, 1);
                    break;
                case 66:
                    actor->swarmDirection = command->arguments[0];
                    SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_SWARM_ATTACK);
                    break;
            }
            i++;
        } while (i < receiver->count[gSceneEventDispatchState->phase]);
}

void CountScript_Absent(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, COUNT_MOVE_ABSENT);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    p->actionTimer++;
}

void CountScript_FacePlayer(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p) == TRUE) {
        SceneActorState_SetAnimation(p, COUNT_MOVE_FACE_PLAYER);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    p->actionTimer++;
}
void CountScript_FacePlayer8(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, COUNT_MOVE_FACE_PLAYER_8);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    p->actionTimer++;
}

void CountScript_RiseOrLand(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, COUNT_MOVE_RISE_OR_LAND);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Turn(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_TURN);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Turn8(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_TURN_8);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_ShakeContract(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, COUNT_MOVE_SHAKE_CONTRACT);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    if (p->actionFinished) {
        SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_FACE_PLAYER);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_ShakeExpand(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_SHAKE_EXPAND);
    if (p->actionFinished) {
        SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_ABSENT);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_Anchored(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_ANCHORED);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Unmirrored(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_UNMIRRORED);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Dash(struct StateActor *p)
{
    struct Count *graphicsActor = (struct Count *)p;
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, COUNT_MOVE_DASH);
        graphicsActor->grabEnabled = 0;
    }
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_RestPose(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_REST_POSE);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_ReleasePose(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_RELEASE_POSE);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_SpecialPose(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, COUNT_MOVE_SPECIAL_POSE);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    if (!p->actionFinished)
        p->actionTimer++;
}

void CountScript_FlashWindup(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_FLASH_WINDUP);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_FlashAlternating(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_FLASH_ALTERNATING);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Vanish(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_VANISH);
    if (p->actionFinished) {
        SceneActorState_EnterPhase(p, COUNT_SCRIPT_HIDDEN);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_Hidden(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, COUNT_MOVE_HIDDEN);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    p->actionTimer++;
}

void CountScript_Reappear(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_REAPPEAR);
    if (p->actionFinished) {
        SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_FACE_PLAYER);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_HazardAttack(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_HAZARD_ATTACK);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Blink(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_BLINK);
    if (p->actionFinished) {
        SceneActorState_StartAction(p, COUNT_MODE_SCRIPT, 0, COUNT_SCRIPT_ABSENT);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_SwarmAttack(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_SWARM_ATTACK);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

static void (*sCountScriptSteps[])(struct StateActor *) = {
    CountScript_Absent,
    CountScript_FacePlayer,
    CountScript_FacePlayer8,
    CountScript_RiseOrLand,
    CountScript_Turn,
    CountScript_Turn8,
    CountScript_ShakeContract,
    CountScript_ShakeExpand,
    CountScript_Anchored,
    CountScript_Unmirrored,
    CountScript_Dash,
    CountScript_RestPose,
    CountScript_ReleasePose,
    CountScript_SpecialPose,
    CountScript_FlashWindup,
    CountScript_FlashAlternating,
    CountScript_Vanish,
    CountScript_Hidden,
    CountScript_Reappear,
    CountScript_HazardAttack,
    CountScript_Blink,
    CountScript_SwarmAttack,
};

void CountScript_Dispatch(struct StateActor *p)
{
    Callback_InvokeActor(p, sCountScriptSteps[p->actionPhase]);
}

int Count_TryStartReaction(struct StateActor *p)
{
    if (p->health <= 0 && p->vulnerable) {
        SceneActorState_SetFlags(p, 2);
        SceneActorState_EnterAction(p, CountMove_Defeat, COUNT_MOVE_DEFEAT);
    }
    p->vulnerable = 0;
    if (SceneActorState_TestFlags(p, 2)) {
        SceneActorState_StartAction(p, COUNT_MODE_REACTION, 0, COUNT_REACTION_DEFEAT);
        return 1;
    } else if (p->actionFlags & 1) {
        SceneActorState_StartAction(p, COUNT_MODE_REACTION, 0, COUNT_REACTION_SWAY);
        return 1;
    }
    return 0;
}

void CountAi_Wait(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p) == TRUE) {
        if (count->floating == 0)
            p->actionAnimation = COUNT_MOVE_FACE_PLAYER;
        else
            SceneActorState_SetAnimation(p, COUNT_MOVE_FACE_PLAYER_8);
    }
    if (p->actionTimer > count->recoveryTimer &&
        Count_StepPatternForFight((struct StateActor *)count)) {
        Count_PickGlideTarget(count, &count->snapPosition);
        SceneActorState_EnterPhase(p, COUNT_AI_GLIDE);
    } else
        p->actionTimer++;
}
void CountAi_Glide(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestFloatingMove(count, COUNT_MOVE_GLIDE);
    if (p->actionFinished) {
        if (count->base.actionState != COUNT_MOVE_RISE_OR_LAND) {
            Count_SelectAttack(count);
            count->recoveryTimer = 60;
            return;
        }
        SceneActorState_SetAnimation((struct StateActor *)count, COUNT_MOVE_GLIDE);
    }
    p->actionTimer++;
}

void CountAi_DrawBack(struct StateActor *p)
{
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_DRAW_BACK);
    if (p->actionFinished)
        SceneActorState_EnterPhase(p, COUNT_AI_DASH);
    else
        p->actionTimer++;
}

void CountAi_BeginGrab(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    SceneActorState_EnterPhase(p, COUNT_AI_GRAB);
    SceneActorState_SetAnimation(p, COUNT_MOVE_GRAB);
    p->actionReset(p);
    p->actionAnimation = COUNT_MOVE_NONE;
    SceneActorState_ClearFlags(p, 0x40);
    count->trackedPlayerEscaped = 0;
}

u8 *TerrainModifiers_FindCellOverride(s32, s32);

static inline s32 ProbeTruncate12(s32 value)
{
    return value >= 0 ? value >> 12 : -((-value) >> 12);
}

static inline void ProbeProject(struct ContactPosition *out, u8 angle, s32 distance)
{
    out->x = ProbeTruncate12(gSineTable[(angle + 0x40) & 0xff] * distance);
    out->y = 0;
    out->z = ProbeTruncate12(gSineTable[angle] * distance);
}

static inline void ProbeAdd(struct ContactPosition *dst, const struct ContactPosition *src)
{
    dst->x += src->x;
    dst->y += src->y;
    dst->z += src->z;
}

static inline s32 ProbeCellAt(struct ContactPosition *p)
{
    s32 x = p->x >> 8;
    s32 z = p->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

static inline u8 *ProbeCellProps(s32 cell)
{
    u8 *p = TerrainModifiers_FindCellOverride(cell, 1);
    if (p)
        return p + 4;
    return gTerrainMap->cells + (cell * 4 + 12);
}

static inline u32 Count_TestPlayerFlags(const struct Player *player, u32 flags)
{
    return player->statusFlags & flags;
}

static inline bool32 ProbeHeightOutOfRange(s32 height, s32 referenceHeight, s32 minDelta,
                                           s32 maxDelta)
{
    u32 delta = height - referenceHeight - minDelta;
    u32 span = maxDelta - minDelta;
    return delta > span;
}

static inline bool32
Count_IsGroundAheadOutOfRange(const struct Count *count, s32 distance)
{
    struct ContactPosition pos;
    const struct SceneActorBody *body = &count->base.body;
    u8 *props;
    struct ContactPosition *at;
    u32 type;
    s32 h;
    ProbeProject(&pos, body->direction, distance);
    ProbeAdd(&pos, &body->position);
    at = &pos;
    props = ProbeCellProps(ProbeCellAt(at));
    type = *props >> 4;
    h = (*props & 0xf) << 8;
    switch (type) {
        case 1:
            h -= (u8)at->z;
            break;
        case 2:
            h -= (u8)at->x;
            break;
    }
    return ProbeHeightOutOfRange(h, count->groundHeight, -0x1ff, 0xff);
}

// confidence=low: grab a player in reach, or advance when the animation ends or the
// forward terrain height is outside the permitted interval.
void CountAi_Dash(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    struct SceneActorBody *body = &count->base.body;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_DASH);
    if (count->grabEnabled == 1) {
        struct ContactPosition off, min, max;
        s32 r;
        ProbeProject(&off, body->direction, 0x80);
        ProbeAdd(&off, &body->position);
        min.x = -0x80;
        min.z = -0x80;
        ProbeAdd(&min, &off);
        max.x = 0x80;
        max.z = 0x80;
        ProbeAdd(&max, &off);
        r = Count_FindPlayerInBox(count, count->playerCount, &min, &max);
        if (r >= 0) {
            if (!Count_TestPlayerFlags(gPlayers[r], 0x40000)) {
                count->trackedPlayer = r;
                CountAi_BeginGrab(p);
                return;
            }
        }
    }
    if (Count_IsGroundAheadOutOfRange(count, 0x190) || p->actionFinished)
        SceneActorState_EnterPhase(p, COUNT_AI_CHARGE_SLIDE);
    else
        p->actionTimer++;
}

static inline void Count_StartRecovery(struct Count *count, u32 duration)
{
    SceneActorState_StartAction((struct StateActor *)count, COUNT_MODE_AI, 0, COUNT_AI_WAIT);
    if (gEngineFlags & 0x1000)
        count->recoveryTimer = 0;
    else
        count->recoveryTimer = duration;
}

void CountAi_RecoilSlide(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_RECOIL_SLIDE);
    if (p->actionFinished)
        Count_StartRecovery(count, 90);
    else
        p->actionTimer++;
}

void CountAi_ChargeSlide(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_CHARGE_SLIDE);
    if (p->actionFinished)
        Count_StartRecovery(count, 30);
    else
        p->actionTimer++;
}
// confidence=low: the tracked player escaping selects the next recovery phase.
void CountAi_Grab(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p)) {
        DEBUG_PRINT();
    }
    if (p->actionFinished) {
        if (count->trackedPlayerEscaped)
            SceneActorState_EnterPhase(p, COUNT_AI_SWING_HEAVY);
        else
            SceneActorState_EnterPhase(p, COUNT_AI_SWING_LIGHT);
    } else {
        p->actionTimer++;
    }
}

void CountAi_SwingLight(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_SWING_LIGHT);
    if (p->actionFinished)
        Count_StartRecovery(count, 30);
    else
        p->actionTimer++;
}

void CountAi_SwingHeavy(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_SWING_HEAVY);
    if (p->actionFinished)
        Count_StartRecovery(count, 30);
    else
        p->actionTimer++;
}

void CountAi_BatShot(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestGroundMove(count, COUNT_MOVE_BAT_SHOT);
    if (p->actionFinished) {
        if (((struct StateActor *)count)->actionState == COUNT_MOVE_RISE_OR_LAND) {
            SceneActorState_SetAnimation((struct StateActor *)count, COUNT_MOVE_BAT_SHOT);
        } else {
            Count_StartRecovery(count, 90);
            return;
        }
    }
    p->actionTimer++;
}
void CountAi_ImpactHazard(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestGroundMove(count, COUNT_MOVE_IMPACT_HAZARD);
    if (p->actionFinished) {
        if (count->base.actionState == COUNT_MOVE_RISE_OR_LAND) {
            SceneActorState_SetAnimation((struct StateActor *)count, COUNT_MOVE_IMPACT_HAZARD);
        } else {
            Count_StartRecovery(count, 150);
            return;
        }
    }
    p->actionTimer++;
}
void ContactActorPool_Start();

void CountAi_VanishIntoSwarm(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    struct SceneActorBody *body = &count->base.body;
    struct ContactPosition pos;
    struct ContactPosition pos2;

    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_VANISH);
    if (p->actionFinished) {
        struct ContactPosition *center = &pos;
        struct ContactPosition *spread;
        s32 health;
        pos = body->position;
        center->y += 200;
        spread = &pos2;
        pos2 = pos;
        health = p->health;
        count->healthAtContactPool = health;
        if (count->contactPool)
            ContactActorPool_Start(count->contactPool, center, spread, 10, 10);
        SceneActorState_EnterPhase(p, COUNT_AI_HIDDEN);
    } else
        p->actionTimer++;
}
void CountAi_Hidden(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_HIDDEN);
    p->actionTimer++;
}
void CountAi_Reappear(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_REAPPEAR);
    if (p->actionFinished)
        Count_StartRecovery(count, 90);
    else
        p->actionTimer++;
}
// confidence=low: variant-dependent recovery animations and timed return to the default action.
void CountAi_Flash(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    if (StateActor_ConsumeActionEntry(p)) {
        if (count->fightKind == 3 && count->flashRequest)
            Count_RequestGroundMove(count, COUNT_MOVE_FLASH_ALTERNATING_2);
        else
            Count_RequestGroundMove(count, COUNT_MOVE_FLASH_WINDUP);
    }
    if (p->actionFinished) {
        if (count->base.actionState == COUNT_MOVE_RISE_OR_LAND) {
            if (count->fightKind == 3 && count->flashRequest)
                SceneActorState_SetAnimation((struct StateActor *)count, COUNT_MOVE_FLASH_ALTERNATING_2);
            else
                SceneActorState_SetAnimation((struct StateActor *)count, COUNT_MOVE_FLASH_WINDUP);
        } else if (p->actionState == COUNT_MOVE_FLASH_WINDUP) {
            if (count->formFlags & COUNT_FORM_H)
                SceneActorState_SetAnimation(p, COUNT_MOVE_FLASH_ALTERNATING);
            else
                SceneActorState_SetAnimation(p, COUNT_MOVE_FLASH_PULSE);
        } else {
            Count_StartRecovery(count, 90);
            return;
        }
    }
    p->actionTimer++;
}

void CountAi_RouteShot(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestGroundMove(count, COUNT_MOVE_ROUTE_SHOT);
    if (p->actionFinished) {
        if (count->base.actionState == COUNT_MOVE_RISE_OR_LAND) {
            SceneActorState_SetAnimation((struct StateActor *)count, COUNT_MOVE_ROUTE_SHOT);
        } else {
            Count_StartRecovery(count, 90);
            return;
        }
    }
    p->actionTimer++;
}
void CountAi_TravelShot(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestGroundMove(count, COUNT_MOVE_TRAVEL_SHOT);
    if (p->actionFinished) {
        if (count->base.actionState == COUNT_MOVE_RISE_OR_LAND) {
            SceneActorState_SetAnimation((struct StateActor *)count, COUNT_MOVE_TRAVEL_SHOT);
        } else {
            Count_StartRecovery(count, 90);
            return;
        }
    }
    p->actionTimer++;
}
void CountReaction_Shrink(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_HIT_SHRINK);
    p->actionTimer++;
}
void CountReaction_Knockback(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_HIT_KNOCKBACK);
    if (p->actionFinished)
        Count_StartRecovery(count, 30);
    p->actionTimer++;
}
void CountReaction_Sway(struct Count *count)
{
    struct StateActor *p = (struct StateActor *)count;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, COUNT_MOVE_HIT_SWAY);
    if (!SceneActorState_TestFlags(p, 1))
        Count_StartRecovery(count, 30);
    else
        p->actionTimer++;
}

void CountReaction_Defeat(struct StateActor *p)
{
    StateActor_ConsumeActionEntry(p);
    p->actionTimer++;
}

/* The steps take the base or the Count around it. */
static void (*sCountAiSteps[])() = {
    CountAi_Wait,
    CountAi_Glide,
    CountAi_DrawBack,
    CountAi_Dash,
    CountAi_RecoilSlide,
    CountAi_ChargeSlide,
    CountAi_Grab,
    CountAi_SwingLight,
    CountAi_SwingHeavy,
    CountAi_BatShot,
    CountAi_ImpactHazard,
    CountAi_VanishIntoSwarm,
    CountAi_Hidden,
    CountAi_Reappear,
    CountAi_Flash,
    CountAi_RouteShot,
    CountAi_TravelShot,
};

void CountAi_Dispatch(struct StateActor *p)
{
    Callback_InvokeActor(p, sCountAiSteps[p->actionPhase]);
}

static void (*sCountReactionSteps[])() = {
    CountReaction_Shrink,
    CountReaction_Knockback,
    CountReaction_Sway,
    CountReaction_Defeat,
};

void CountReaction_Dispatch(struct StateActor *p)
{
    Callback_InvokeActor(p, sCountReactionSteps[p->actionPhase]);
}

static void (*sCountAiTables[])(struct StateActor *) = {
    CountAi_Dispatch,
};

void Count_UpdateAiMode(struct StateActor *p)
{
    if (!PlayerSlot_ReadStatus(0, 4)) {
        if (Count_TryStartReaction(p) == 0) {
            Callback_InvokeActor(p, sCountAiTables[p->actionIndex]);
        }
    }
}

static void (*sCountReactionTables[])(struct StateActor *) = {
    CountReaction_Dispatch,
};

void Count_UpdateReactionMode(struct StateActor *p)
{
    Callback_InvokeActor(p, sCountReactionTables[p->actionIndex]);
}

static void (*sCountScriptTables[])(struct StateActor *) = {
    CountScript_Dispatch,
};

void Count_UpdateScriptMode(struct StateActor *p)
{
    Callback_InvokeActor(p, sCountScriptTables[p->actionIndex]);
}

static void (*sCountModes[])(struct StateActor *) = {
    Count_UpdateAiMode,
    Count_UpdateReactionMode,
    Count_UpdateScriptMode,
};

void Count_UpdateController(struct StateActor *p)
{
    p->stepFlags = 0;
    Callback_InvokeActor(p, sCountModes[p->actionMode]);
}

void CountMove_FacePlayer(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    int sequence;
    if (!p->locked)
        SceneActors_SetFacing(p, p->requestedAngle);
    if (p->actionChanged) {
        p->actionChanged = 0;
        if (p->locked)
            SceneActors_SetFacing(p, p->savedFacing);
        sequence = (count->formFlags & COUNT_FORM_GUARDED) ? 5 : 43;
        SceneActors_StartDirectionalAnimation(p, &count->animation, &count->animationResource,
                                              sequence, 1, 1, 4);
    } else {
        sequence = (count->formFlags & COUNT_FORM_GUARDED) ? 5 : 43;
        SceneActors_StartDirectionalAnimation(p, &count->animation, &count->animationResource,
                                              sequence, 1, 1, 1);
    }
    count->hoverMin = 0;
    count->hoverMax = 0;
    count->floating = 0;
    if (!p->actionTryUpdate(p)) {
        SceneActorState_SetFlags(p, 0x40);
        p->actionReset(p);
    }
}
void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);

void CountMove_FacePlayer8(struct StateActor *p)
{
    struct Count *count = (struct Count *)p;
    int sequence;
    if (!p->locked)
        SceneActors_SetFacing(p, p->requestedAngle);
    if (p->actionChanged) {
        p->actionChanged = 0;
        if (p->locked)
            SceneActors_SetFacing(p, p->savedFacing);
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 0;
        else
            sequence = 38;
        SceneActors_StartEightDirectionAnimation(p, &count->animation, &count->animationResource,
                                                 sequence, 1, 1, 4);
    } else {
        if (count->formFlags & COUNT_FORM_GUARDED)
            sequence = 0;
        else
            sequence = 38;
        SceneActors_StartEightDirectionAnimation(p, &count->animation, &count->animationResource,
                                                 sequence, 1, 1, 1);
    }
    if (!p->actionTryUpdate(p)) {
        SceneActorState_SetFlags(p, 0x40);
        p->actionReset(p);
    }
}
