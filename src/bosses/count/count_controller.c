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

static inline void SceneActorGraphics_SelectPalette(struct Count *actor, s32 bank)
{
    if (bank == 0)
        actor->animation.palette = (u16 *)actor->paletteNormal;
    else if (bank == 1)
        actor->animation.palette = (u16 *)actor->paletteSpecial;
    else {
        CpuSet(gPaletteBankData + bank * 32, actor->paletteDefault, 0x04000008);
        actor->animation.palette = (u16 *)actor->paletteDefault;
    }
}

void Count_ResetPaletteBlend(struct Count *actor)
{
    if (actor->blend.mode) {
        actor->blend.amount = 0;
        actor->blend.mode = 0;
        actor->blend.resource = Count_GetPaletteBank((struct StateActor *)actor);
        SceneActorGraphics_SelectPalette(
            actor, Count_GetPaletteBank((struct StateActor *)actor));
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
    struct Count *actor = owner;
    struct Count *victim = owner;
    struct SceneActorBody *body = &actor->base.body;
    u32 mode;
    u32 flags;
    struct ContactReactionVector size;
    if (actor->invulnerableFrames)
        return;
    mode = gPlayers[0]->actionMode;
    Collision_CalculateDamageResponse(source, contact);
    if (actor->fightKind == 1 && mode != 2)
        contact->cost = 0;
    if (!(gEngineFlags & 0x1000))
        PlayerStats_AddContactHundredths(source, contact, actor->contactStatHundredths);
    actor->pendingDamage = contact->cost;
    if (contact->cost == 0) {
        Sound_PlaySongChecked(0x211);
        actor->paletteRestoreTimer = 10;
        actor->animation.palette = (u16 *)actor->paletteNormal;
        size.x = 16;
        size.y = 0;
        size.z = 16;
        DamageNumberDisplay_Show(contact, contact->cost, 0, &body->position, &size, 1);
    }
    if (ContactCollider_TestFlags(source, 0x100))
        actor->hitAngle = source->direction;
    else
        actor->hitAngle = Math_Atan2(contact->x - source->x, contact->z - source->z);
    flags = source->statRewardFlags;
    victim->base.hitStatRewardFlags = flags;
    flags = source->reactionFlags;
    victim->base.hitReactionFlags = flags;
    actor->invulnerableFrames = source->responseValue;
    PlayerStats_AddContactHundredths(source, contact, victim->base.contactHundredths);
    if (actor->pendingDamage > 0 && ContactCollider_TestReactionFlags(source, 1))
        actor->pendingSpecialHit = 1;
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
    struct Count *actor = (struct Count *)p;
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
    Collider_SetAttackProperties(drawable, actor->attackWidth0,
                                 actor->attackHeight0, 0, flags,
                                 actor->attackDepth0);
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

void Count_UpdateAttackColliderSize(struct Count *actor)
{
    struct ContactCollider *drawable = &actor->attackCollider;
    if (SceneActorState_TestFlags((struct StateActor *)actor, 0x40000))
        actor->attackColliderFloating = 1;
    else
        actor->attackColliderFloating = 0;
    if (actor->attackColliderFloating != actor->previousAttackColliderFloating) {
        switch (actor->attackColliderFloating) {
            case 0:
                Collider_SetAttackProperties(drawable, actor->attackWidth0,
                                             actor->attackHeight0, 0, 0,
                                             actor->attackDepth0);
                break;
            case 1:
                Collider_SetAttackProperties(drawable, actor->attackWidth1,
                                             actor->attackHeight1, 0, 0x60000,
                                             actor->attackDepth1);
                break;
        }
        actor->previousAttackColliderFloating = actor->attackColliderFloating;
    }
}

void Count_UpdateHover(struct Count *actor)
{
    actor->hoverHeight += actor->hoverStep;
    if (actor->hoverStep > 0) {
        if (actor->hoverHeight >= actor->hoverMax) {
            actor->hoverHeight = actor->hoverMax;
            actor->hoverStep = -32;
        }
    } else {
        if (actor->hoverHeight <= actor->hoverMin) {
            actor->hoverHeight = actor->hoverMin;
            actor->hoverStep = 32;
        }
    }
}

s32 Count_GetSunlight(struct StateActor *p)
{
    s32 r;
    if (gPlayerEffectPendingCount != 0) {
        r = 4;
    } else if (AreaEffect_IsPositionCovered(&p->target) == 0) {
        r = 0;
    } else {
        r = gGameState->sunLevel;
    }
    return r;
}

void Count_RequestFloatingMove(struct StateActor *p, u32 v)
{
    if (p->variant == 0)
        v = 3;
    p->actionAnimation = v;
}

void Count_RequestGroundMove(struct StateActor *p, u32 v)
{
    if (p->variant == 1)
        v = 3;
    p->actionAnimation = v;
}

void SceneActors_StartDirectionalAnimation(void *, void *, void *, int, int, int, int);

void Count_StartVanishing(struct StateActorPos *position)
{
    struct StateActor *p = SceneActors_GetBySlot(0);
    if (p) {
        struct Count *actor = (struct Count *)p;
        int sequence;
        SceneActorState_StartAction(p, 0, 0, 13);
        p->target = *position;
        SceneActors_SetFacing(p, p->requestedAngle);
        sequence = (actor->formFlags & 1) ? 24 : 62;
        SceneActors_StartDirectionalAnimation(p, &actor->animation, &actor->animationResource,
                                              sequence, 1, 1, 6);
        Sound_PlaySongChecked(839);
        Sound_PlaySongChecked(1335);
    }
}
void ContactActorPool_RequestClear(struct ContactActorPool *);

void Count_RequestContactPoolClear(void)
{
    struct Count *actor = (struct Count *)SceneActors_GetBySlot(0);
    if (actor && actor->contactPool)
        ContactActorPool_RequestClear(actor->contactPool);
}
void Count_RequestContactPoolClear(void);

void Count_QueueDamage(int amount)
{
    struct StateActor *p;
    struct Count *actor;
    int remaining, diff;
    if (amount <= 0)
        return;
    p = SceneActors_GetBySlot(0);
    if (!p)
        return;
    actor = (struct Count *)p;
    actor->queuedDamage += amount;
    remaining = p->health - actor->queuedDamage;
    if (remaining > 1) {
        diff = remaining - actor->healthAtContactPool;
        if (diff < 0)
            diff = -diff;
        if (diff < 50)
            return;
    }
    Count_RequestContactPoolClear();
}
void Count_QueueHeal(int amount)
{
    struct Count *actor;
    if (amount > 0) {
        actor = (struct Count *)SceneActors_GetBySlot(0);
        if (actor)
            actor->queuedHeal += amount;
    }
}
// confidence=low: index of the first of the count tracked positions at 0x110 that lies inside
// the box min..max on x and z, or -1.
static inline s32 SceneGraphicsActor_GetPlayerPosition(struct Count *actor, s32 index,
                                                       struct ContactPosition **out)
{
    *out = actor->base.playerPositions[index];
    return *out != NULL;
}

s32 Count_FindPlayerInBox(void *owner, s32 count, struct ContactPosition *min,
                                struct ContactPosition *max)
{
    struct Count *actor = owner;
    s32 i;
    for (i = 0; i < count; i++) {
        struct ContactPosition *pos;
        SceneGraphicsActor_GetPlayerPosition(actor, i, &pos);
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
static BurstVec sSceneActorBurstOffsets[8] = {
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
        pos.x = (s16)(p->x + sSceneActorBurstOffsets[i].x - 16) + (BurstRandom(data) & 0x1f);
        pos.y = (s16)(p->y + sSceneActorBurstOffsets[i].y - 16) + (BurstRandom(data) & 0x1f);
        pos.z = (s16)(p->z + sSceneActorBurstOffsets[i].z - 16) + (BurstRandom(data) & 0x1f);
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
void Count_StopBackgroundFlash(struct Count *actor)
{
    BackgroundFlash_BeginDisappearance(actor->backgroundFlash);
    actor->flashTimer = 0;
}
void CountMove_HitShrink(void *, int);
void CountMove_HitKnockback(void *, int);
void CountMove_Defeat(void *, int);
void WirelessGame_AddItem(void *, s32);

// confidence=low: damage handler: 0 shows the damage number and starts the shrinking reaction
// (wireless games may award an item when hit from the front), 2 starts a knockback, 1 a death.
s32 Count_OnDamage(struct StateActor *p, s32 kind, s32 damage)
{
    struct Count *actor = (struct Count *)p;
    struct SceneActorBody *body = &actor->base.body;
    s32 result = 1;
    switch (kind) {
        case 0: {
            s32 shown = damage;
            if (actor->fightKind == 1 && gPlayers[0]->actionMode != 2) {
                shown = 0;
                result = 0;
            }
            if (damage > 0) {
                struct ContactReactionVector size;
                size.x = 0x20;
                size.y = 0;
                size.z = 0x20;
                DamageNumberDisplay_Show(&actor->hitCollider, shown, 0, &body->position, &size,
                                         1);
            }
            if (SceneActorState_TestFlags(p, 0x100000))
                Count_StopBackgroundFlash(actor);
            SceneActorState_StartAction(p, 1, 0, 0);
            SceneActorState_EnterAction(p, CountMove_HitShrink, 0x16);
            if (gEngineFlags & 0x1000) {
                if (WirelessGame_TryAddCyclingItem(&body->position)) {
                    s32 difference = actor->hitCollider.direction -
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
            SceneActorState_StartAction(p, 1, 0, 1);
            SceneActorState_EnterAction(p, CountMove_HitKnockback, 0x17);
            actor->hitAngle = body->direction + 0x80;
            break;
        case 1:
            actor->hitAngle = actor->base.players[0]->unk2D;
            SceneActorState_SetFlags(p, 2);
            SceneActorState_StartAction(p, 1, 0, 3);
            SceneActorState_EnterAction(p, CountMove_Defeat, 0x19);
            break;
    }
    return result;
}
void Count_StepPattern(struct StateActor *p, const u8 *tbl)
{
    struct Count *actor = (struct Count *)p;
    actor->previousPatternStep = actor->patternStep;
    actor->patternStep =
        *(tbl + actor->patternRow * 8 + actor->patternColumn);
    actor->patternColumn++;
    if (actor->patternColumn > 7)
        actor->patternColumn = 0;
}
static u8 sSceneActorStepTableKind0[] = {
    0, 0, 2, 2, 1, 0, 1, 4, 1, 1, 4, 0, 0, 2, 2, 0, 0, 1, 2, 2, 1, 0, 4, 1, 0, 0, 2, 2, 1, 1, 4, 0,
};
static u8 sSceneActorStepTableKind1[] = {
    0, 0, 2, 2, 1, 0, 1, 3, 1, 1, 3, 0, 0, 2, 2, 0, 0, 1, 2, 2, 1, 0, 3, 1, 0, 0, 2, 2, 1, 1, 3, 0,
};
static u8 sSceneActorStepTableKind2[] = {
    0, 0, 2, 2, 1, 0, 1, 4, 1, 1, 4, 0, 0, 2, 2, 0, 0, 1, 2, 2, 1, 0, 4, 1, 0, 0, 2, 2, 1, 1, 4, 0,
};
static u8 sSceneActorStepTableKind3[] = {
    0, 2, 2, 6, 1, 2, 2, 5, 2, 6, 2, 5, 2, 6, 2, 0, 2, 5, 2, 2, 6, 0, 2, 1, 6, 2, 5, 0, 2, 2, 1, 2,
};

void Count_StepPattern(struct StateActor *p, const u8 *tbl);

int Count_StepPatternForFight(struct StateActor *p)
{
    switch (((struct Count *)p)->fightKind) {
        case 0:
            Count_StepPattern(p, sSceneActorStepTableKind0);
            return 1;
        case 1:
            Count_StepPattern(p, sSceneActorStepTableKind1);
            return 1;
        case 2:
            Count_StepPattern(p, sSceneActorStepTableKind2);
            return 1;
        case 3:
            Count_StepPattern(p, sSceneActorStepTableKind3);
            return 1;
    }
    return 0;
}
// confidence=low: chooses the next action phase from the reaction kind and flash state.
static inline s32 SceneActorState_GetHealthRatio(const struct StateActor *actor)
{
    s32 ratio = actor->healthRatio;
    return ratio;
}

void Count_SelectAttack(struct Count *actor)
{
    struct StateActor *state = (struct StateActor *)actor;
    if (actor->fightKind == 3) {
        if (actor->flashRequest) {
            SceneActorState_EnterPhase(state, 14);
            return;
        }
    } else {
        if (actor->flashRequest == 3)
            Count_StopBackgroundFlash(actor);
        else if (actor->flashRequest) {
            SceneActorState_EnterPhase(state, 14);
            return;
        }
    }
    switch (actor->patternStep) {
        case 0:
            SceneActorState_EnterPhase(state, 9);
            return;
        case 1:
            SceneActorState_EnterPhase(state, 10);
            return;
        case 2:
            if (actor->fightKind != 3 && SceneActorState_GetHealthRatio(state) <= 63)
                actor->grabEnabled = 1;
            else
                actor->grabEnabled = 0;
            SceneActorState_EnterPhase(state, 2);
            return;
        case 3:
            SceneActorState_EnterPhase(state, 11);
            return;
        case 4:
            if (SceneActorState_GetHealthRatio(state) <= 63)
                SceneActorState_EnterPhase(state, 14);
            else
                SceneActorState_EnterPhase(state, 11);
            return;
        case 5:
            SceneActorState_EnterPhase(state, 15);
            return;
        case 6:
            SceneActorState_EnterPhase(state, 16);
            return;
    }
}
// confidence=low: reaction-kind selector controls the far-point mode and motion timer.
void Path_SnapToRandomFarPoint(void *, void *, u32, u32);
void Count_PickGlideTarget(struct Count *actor,
                                          struct ContactPosition *position)
{
    struct SceneActorBody *body = &actor->base.body;
    switch (actor->patternStep) {
        case 0:
            Path_SnapToRandomFarPoint(position, &body->position, 0, 65536);
            actor->approachFrames = 64;
            return;
        case 1:
            Path_SnapToRandomFarPoint(position, &body->position, 2, 65536);
            actor->approachFrames = 64;
            return;
        case 2:
            Path_SnapToRandomFarPoint(position, &body->position, 1, 65536);
            actor->approachFrames = 32;
            return;
        case 3:
            Path_SnapToRandomFarPoint(position, &body->position, 3, 65536);
            actor->approachFrames = 64;
            return;
        case 4:
            Path_SnapToRandomFarPoint(position, &body->position, 3, 65536);
            actor->approachFrames = 64;
            return;
        case 5:
            Path_SnapToRandomFarPoint(position, &body->position, 3, 65536);
            actor->approachFrames = 64;
            return;
        case 6:
            Path_SnapToRandomFarPoint(position, &body->position, 2, 65536);
            actor->approachFrames = 64;
            return;
        default:
            *position = *(struct ContactPosition *)&((struct StateActor *)actor)->target;
            break;
    }
    actor->approachFrames = 64;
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
                    SceneActorState_StartAction(p, 2, 0, 0);
                    break;
                case 1:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, 2, 0, 1);
                    break;
                case 3:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, 2, 0, 2);
                    break;
                case 4:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, 2, 0, 3);
                    break;
                case 5:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, 2, 0, 4);
                    break;
                case 6:
                    p->savedFacing = (command->arguments[0] + 5) << 5;
                    SceneActorState_StartAction(p, 2, 0, 5);
                    break;
                case 7:
                    SceneActorState_StartAction(p, 2, 0, 6);
                    break;
                case 8:
                    SceneActorState_StartAction(p, 2, 0, 7);
                    break;
                case 10:
                    SceneActorState_StartAction(p, 2, 0, 8);
                    break;
                case 11:
                    SceneActorState_StartAction(p, 2, 0, 9);
                    break;
                case 12:
                    actor->snapPosition.x = command->arguments[0];
                    actor->snapPosition.y = command->arguments[1];
                    actor->snapPosition.z = command->arguments[2];
                    SceneActorState_StartAction(p, 2, 0, 10);
                    break;
                case 19:
                    SceneActorState_StartAction(p, 2, 0, 11);
                    break;
                case 20:
                    SceneActorState_StartAction(p, 2, 0, 12);
                    break;
                case 21:
                    SceneActorState_StartAction(p, 2, 0, 13);
                    break;
                case 23:
                    SceneActorState_StartAction(p, 2, 0, 14);
                    break;
                case 24:
                    SceneActorState_StartAction(p, 2, 0, 15);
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
                    SceneActorState_StartAction(p, 2, 0, 16);
                    break;
                case 14:
                    SceneActorState_StartAction(p, 2, 0, 18);
                    break;
                case 22:
                    p->targetPosition.x = command->arguments[0];
                    p->targetPosition.y = command->arguments[1];
                    p->targetPosition.z = command->arguments[2];
                    SceneActorState_StartAction(p, 2, 0, 19);
                    break;
                case 18:
                    SceneActorState_StartAction(p, 2, 0, 20);
                    break;
                case 15:
                    if (command->arguments[0] == 0) {
                        actor->blend.amount = 0;
                        actor->blend.mode = 0;
                        actor->blend.resource =
                            Count_GetPaletteBank((struct StateActor *)actor);
                        SceneActorGraphics_SelectPalette(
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
                    SceneActorState_StartAction(p, 2, 0, 21);
                    break;
            }
            i++;
        } while (i < receiver->count[gSceneEventDispatchState->phase]);
}

void CountScript_Stationary(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, 0x1a);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    p->actionTimer++;
}

void CountScript_FacePlayer(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p) == TRUE) {
        SceneActorState_SetAnimation(p, 1);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    p->actionTimer++;
}
void CountScript_FacePlayer8(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, 2);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    p->actionTimer++;
}

void CountScript_RiseOrLand(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, 3);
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
        SceneActorState_SetAnimation(p, 0x1b);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Turn8(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x1C);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_ShakeContract(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, 0x1d);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    if (p->actionFinished) {
        SceneActorState_StartAction(p, 2, 0, 1);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_ShakeExpand(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x1e);
    if (p->actionFinished) {
        SceneActorState_StartAction(p, 2, 0, 0);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_Anchored(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x23);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Unmirrored(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x24);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Dash(struct StateActor *p)
{
    struct Count *graphicsActor = (struct Count *)p;
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, 6);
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
        SceneActorState_SetAnimation(p, 0x20);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_ReleasePose(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x21);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_SpecialPose(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, 0x22);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    if (!p->actionFinished)
        p->actionTimer++;
}

void CountScript_FlashWindup(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x11);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_FlashAlternating(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x13);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Vanish(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0xe);
    if (p->actionFinished) {
        SceneActorState_EnterPhase(p, 0x11);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_Hidden(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p)) {
        SceneActorState_SetAnimation(p, 0xf);
        Trigger_ConsumePending(p->receiver2, 1);
    }
    p->actionTimer++;
}

void CountScript_Reappear(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x10);
    if (p->actionFinished) {
        SceneActorState_StartAction(p, 2, 0, 1);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_HazardAttack(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x1F);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

void CountScript_Blink(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x25);
    if (p->actionFinished) {
        SceneActorState_StartAction(p, 2, 0, 0);
        Trigger_ConsumePending(p->receiver2, 1);
    } else
        p->actionTimer++;
}

void CountScript_SwarmAttack(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 0x27);
    if (p->actionFinished)
        Trigger_ConsumePending(p->receiver2, 1);
    else
        p->actionTimer++;
}

static void (*sSceneActorPhaseHandlers[])(struct StateActor *) = {
    CountScript_Stationary,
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
    Callback_InvokeActor(p, sSceneActorPhaseHandlers[p->actionPhase]);
}

int Count_TryStartReaction(struct StateActor *p)
{
    if (p->health <= 0 && p->vulnerable) {
        SceneActorState_SetFlags(p, 2);
        SceneActorState_EnterAction(p, CountMove_Defeat, 25);
    }
    p->vulnerable = 0;
    if (SceneActorState_TestFlags(p, 2)) {
        SceneActorState_StartAction(p, 1, 0, 3);
        return 1;
    } else if (p->actionFlags & 1) {
        SceneActorState_StartAction(p, 1, 0, 2);
        return 1;
    }
    return 0;
}

void CountAi_Wait(struct StateActor *p)
{
    struct Count *actor = (struct Count *)p;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p) == TRUE) {
        if (actor->floating == 0)
            p->actionAnimation = 1;
        else
            SceneActorState_SetAnimation(p, 2);
    }
    if (p->actionTimer > actor->recoveryTimer &&
        Count_StepPatternForFight((struct StateActor *)actor)) {
        Count_PickGlideTarget(actor, &actor->snapPosition);
        SceneActorState_EnterPhase(p, 1);
    } else
        p->actionTimer++;
}
void CountAi_Glide(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestFloatingMove(actor, 4);
    if (p->actionFinished) {
        if (actor->base.actionState != 3) {
            Count_SelectAttack(actor);
            actor->recoveryTimer = 60;
            return;
        }
        SceneActorState_SetAnimation((struct StateActor *)actor, 4);
    }
    p->actionTimer++;
}

void CountAi_Lunge(struct StateActor *p)
{
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 5);
    if (p->actionFinished)
        SceneActorState_EnterPhase(p, 3);
    else
        p->actionTimer++;
}

void CountAi_BeginGrab(struct StateActor *p)
{
    struct Count *actor = (struct Count *)p;
    SceneActorState_EnterPhase(p, 6);
    SceneActorState_SetAnimation(p, 9);
    p->actionReset(p);
    p->actionAnimation = 0;
    SceneActorState_ClearFlags(p, 0x40);
    actor->trackedPlayerEscaped = 0;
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

static inline u32 SceneActorState_TestPlayerFlags(const struct Player *player, u32 flags)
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
SceneActorGraphics_IsForwardGroundOutOfRange(const struct Count *actor, s32 distance)
{
    struct ContactPosition pos;
    const struct SceneActorBody *body = &actor->base.body;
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
    return ProbeHeightOutOfRange(h, actor->groundHeight, -0x1ff, 0xff);
}

// confidence=low: grab a player in reach, or advance when the animation ends or the
// forward terrain height is outside the permitted interval.
void CountAi_Dash(struct StateActor *p)
{
    struct Count *actor = (struct Count *)p;
    struct SceneActorBody *body = &actor->base.body;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 6);
    if (actor->grabEnabled == 1) {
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
        r = Count_FindPlayerInBox(actor, actor->playerCount, &min, &max);
        if (r >= 0) {
            if (!SceneActorState_TestPlayerFlags(gPlayers[r], 0x40000)) {
                actor->trackedPlayer = r;
                CountAi_BeginGrab(p);
                return;
            }
        }
    }
    if (SceneActorGraphics_IsForwardGroundOutOfRange(actor, 0x190) || p->actionFinished)
        SceneActorState_EnterPhase(p, 5);
    else
        p->actionTimer++;
}

static inline void SceneActorState_StartRecovery(struct Count *actor, u32 duration)
{
    SceneActorState_StartAction((struct StateActor *)actor, 0, 0, 0);
    if (gEngineFlags & 0x1000)
        actor->recoveryTimer = 0;
    else
        actor->recoveryTimer = duration;
}

void CountAi_RecoilSlide(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 7);
    if (p->actionFinished)
        SceneActorState_StartRecovery(actor, 90);
    else
        p->actionTimer++;
}

void CountAi_ChargeSlide(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 8);
    if (p->actionFinished)
        SceneActorState_StartRecovery(actor, 30);
    else
        p->actionTimer++;
}
// confidence=low: the tracked player escaping selects the next recovery phase.
void CountAi_Grab(struct StateActor *p)
{
    struct Count *actor = (struct Count *)p;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p)) {
        DEBUG_PRINT();
    }
    if (p->actionFinished) {
        if (actor->trackedPlayerEscaped)
            SceneActorState_EnterPhase(p, 8);
        else
            SceneActorState_EnterPhase(p, 7);
    } else {
        p->actionTimer++;
    }
}

void CountAi_SwingLight(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 10);
    if (p->actionFinished)
        SceneActorState_StartRecovery(actor, 30);
    else
        p->actionTimer++;
}

void CountAi_SwingHeavy(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 11);
    if (p->actionFinished)
        SceneActorState_StartRecovery(actor, 30);
    else
        p->actionTimer++;
}

void CountAi_BatShot(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestGroundMove(actor, 12);
    if (p->actionFinished) {
        if (((struct StateActor *)actor)->actionState == 3) {
            SceneActorState_SetAnimation((struct StateActor *)actor, 12);
        } else {
            SceneActorState_StartRecovery(actor, 90);
            return;
        }
    }
    p->actionTimer++;
}
void CountAi_ImpactHazard(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestGroundMove(actor, 13);
    if (p->actionFinished) {
        if (actor->base.actionState == 3) {
            SceneActorState_SetAnimation((struct StateActor *)actor, 13);
        } else {
            SceneActorState_StartRecovery(actor, 150);
            return;
        }
    }
    p->actionTimer++;
}
void ContactActorPool_Start();

void CountAi_VanishIntoSwarm(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    struct SceneActorBody *body = &actor->base.body;
    struct ContactPosition pos;
    struct ContactPosition pos2;

    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 14);
    if (p->actionFinished) {
        struct ContactPosition *center = &pos;
        struct ContactPosition *spread;
        s32 health;
        pos = body->position;
        center->y += 200;
        spread = &pos2;
        pos2 = pos;
        health = p->health;
        actor->healthAtContactPool = health;
        if (actor->contactPool)
            ContactActorPool_Start(actor->contactPool, center, spread, 10, 10);
        SceneActorState_EnterPhase(p, 12);
    } else
        p->actionTimer++;
}
void CountAi_Hidden(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 15);
    p->actionTimer++;
}
void CountAi_Reappear(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 16);
    if (p->actionFinished)
        SceneActorState_StartRecovery(actor, 90);
    else
        p->actionTimer++;
}
// confidence=low: variant-dependent recovery animations and timed return to the default action.
void CountAi_Flash(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(p)) {
        if (actor->fightKind == 3 && actor->flashRequest)
            Count_RequestGroundMove(actor, 38);
        else
            Count_RequestGroundMove(actor, 17);
    }
    if (p->actionFinished) {
        if (actor->base.actionState == COUNT_MOVE_RISE_OR_LAND) {
            if (actor->fightKind == 3 && actor->flashRequest)
                SceneActorState_SetAnimation((struct StateActor *)actor, 38);
            else
                SceneActorState_SetAnimation((struct StateActor *)actor, 17);
        } else if (p->actionState == COUNT_MOVE_FLASH_WINDUP) {
            if (actor->formFlags & 4)
                SceneActorState_SetAnimation(p, 19);
            else
                SceneActorState_SetAnimation(p, 18);
        } else {
            SceneActorState_StartRecovery(actor, 90);
            return;
        }
    }
    p->actionTimer++;
}

void CountAi_RouteShot(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestGroundMove(actor, 20);
    if (p->actionFinished) {
        if (actor->base.actionState == COUNT_MOVE_RISE_OR_LAND) {
            SceneActorState_SetAnimation((struct StateActor *)actor, 20);
        } else {
            SceneActorState_StartRecovery(actor, 90);
            return;
        }
    }
    p->actionTimer++;
}
void CountAi_TravelShot(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    p->vulnerable = 1;
    if (StateActor_ConsumeActionEntry(p))
        Count_RequestGroundMove(actor, 21);
    if (p->actionFinished) {
        if (actor->base.actionState == COUNT_MOVE_RISE_OR_LAND) {
            SceneActorState_SetAnimation((struct StateActor *)actor, 21);
        } else {
            SceneActorState_StartRecovery(actor, 90);
            return;
        }
    }
    p->actionTimer++;
}
void CountReaction_Shrink(struct StateActor *p)
{
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 22);
    p->actionTimer++;
}
void CountReaction_Knockback(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 23);
    if (p->actionFinished)
        SceneActorState_StartRecovery(actor, 30);
    p->actionTimer++;
}
void CountReaction_Sway(struct Count *actor)
{
    struct StateActor *p = (struct StateActor *)actor;
    if (StateActor_ConsumeActionEntry(p))
        SceneActorState_SetAnimation(p, 24);
    if (!SceneActorState_TestFlags(p, 1))
        SceneActorState_StartRecovery(actor, 30);
    else
        p->actionTimer++;
}

void CountReaction_Defeat(struct StateActor *p)
{
    StateActor_ConsumeActionEntry(p);
    p->actionTimer++;
}

/* The handlers take a StateActor or the SceneGraphicsActor around it. */
static void (*sSceneActorPrimaryActionHandlers[])() = {
    CountAi_Wait,
    CountAi_Glide,
    CountAi_Lunge,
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
    Callback_InvokeActor(p, sSceneActorPrimaryActionHandlers[p->actionPhase]);
}

static void (*sSceneActorSecondaryActionHandlers[])() = {
    CountReaction_Shrink,
    CountReaction_Knockback,
    CountReaction_Sway,
    CountReaction_Defeat,
};

void CountReaction_Dispatch(struct StateActor *p)
{
    Callback_InvokeActor(p, sSceneActorSecondaryActionHandlers[p->actionPhase]);
}

static void (*sSceneActorActiveActionUpdates[])(struct StateActor *) = {
    CountAi_Dispatch,
};

void Count_UpdateAiMode(struct StateActor *p)
{
    if (!PlayerSlot_ReadStatus(0, 4)) {
        if (Count_TryStartReaction(p) == 0) {
            Callback_InvokeActor(p, sSceneActorActiveActionUpdates[p->actionIndex]);
        }
    }
}

static void (*sSceneActorSecondaryActionUpdates[])(struct StateActor *) = {
    CountReaction_Dispatch,
};

void Count_UpdateReactionMode(struct StateActor *p)
{
    Callback_InvokeActor(p, sSceneActorSecondaryActionUpdates[p->actionIndex]);
}

static void (*sSceneActorPassiveActionUpdates[])(struct StateActor *) = {
    CountScript_Dispatch,
};

void Count_UpdateScriptMode(struct StateActor *p)
{
    Callback_InvokeActor(p, sSceneActorPassiveActionUpdates[p->actionIndex]);
}

static void (*sSceneActorControllerModeUpdates[])(struct StateActor *) = {
    Count_UpdateAiMode,
    Count_UpdateReactionMode,
    Count_UpdateScriptMode,
};

void Count_UpdateController(struct StateActor *p)
{
    p->unkA1 = 0;
    Callback_InvokeActor(p, sSceneActorControllerModeUpdates[p->actionMode]);
}

void CountMove_FacePlayer(struct StateActor *p)
{
    struct Count *actor = (struct Count *)p;
    int sequence;
    if (!p->locked)
        SceneActors_SetFacing(p, p->requestedAngle);
    if (p->actionChanged) {
        p->actionChanged = 0;
        if (p->locked)
            SceneActors_SetFacing(p, p->savedFacing);
        sequence = (actor->formFlags & 1) ? 5 : 43;
        SceneActors_StartDirectionalAnimation(p, &actor->animation, &actor->animationResource,
                                              sequence, 1, 1, 4);
    } else {
        sequence = (actor->formFlags & 1) ? 5 : 43;
        SceneActors_StartDirectionalAnimation(p, &actor->animation, &actor->animationResource,
                                              sequence, 1, 1, 1);
    }
    actor->hoverMin = 0;
    actor->hoverMax = 0;
    actor->floating = 0;
    if (!p->actionTryUpdate(p)) {
        SceneActorState_SetFlags(p, 0x40);
        p->actionReset(p);
    }
}
void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);

void CountMove_FacePlayer8(struct StateActor *p)
{
    struct Count *actor = (struct Count *)p;
    int sequence;
    if (!p->locked)
        SceneActors_SetFacing(p, p->requestedAngle);
    if (p->actionChanged) {
        p->actionChanged = 0;
        if (p->locked)
            SceneActors_SetFacing(p, p->savedFacing);
        if (actor->formFlags & 1)
            sequence = 0;
        else
            sequence = 38;
        SceneActors_StartEightDirectionAnimation(p, &actor->animation, &actor->animationResource,
                                                 sequence, 1, 1, 4);
    } else {
        if (actor->formFlags & 1)
            sequence = 0;
        else
            sequence = 38;
        SceneActors_StartEightDirectionAnimation(p, &actor->animation, &actor->animationResource,
                                                 sequence, 1, 1, 1);
    }
    if (!p->actionTryUpdate(p)) {
        SceneActorState_SetFlags(p, 0x40);
        p->actionReset(p);
    }
}
