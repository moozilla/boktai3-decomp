#include "engine/math/math_shift.h"
#include "global.h"
#include "monsters/axe/axe.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/actor/scene_actor_behavior.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_reaction.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "player/player.h"
#include "scene/collision/contact_swarm.h"
#include "engine/math/movement_curve.h"
#include "bosses/vanargand/vanargand_parts.h"

void Axe_OnSecondaryColliderContact(void)
{
}

// confidence=low: contact sets a latch and disables both actor colliders.

void Axe_OnTwinBodyContact(void *a, void *b, struct Axe *s)
{
    if (!(s->twinFlags & AXE_TWIN_HIT)) {
        s->twinFlags |= AXE_TWIN_HIT;
        {
            struct ContactCollider *p;
            (&s->chase.base.colliderB)->flags |= CONTACT_COLLIDER_DISABLED;
        }
        {
            struct ContactCollider *p;
            (&s->chase.base.colliderA)->flags |= CONTACT_COLLIDER_DISABLED;
        }
    }
}

void Axe_OnAttackColliderContact(void)
{
}

void SceneActorBehavior_ApplyContactReaction(struct SceneActorBehaviorContactView *,
                                             struct SceneActorBehaviorContactView *, void *);

void Axe_UpdateTwinFlash(void);

static inline u16 Axe_ContactResponse(const struct SceneActorBehaviorContactView *contact)
{
    return contact->parameter44;
}

static inline s32 Axe_ReadContactIndex(const s32 *index)
{
    return *index;
}

static inline s32 Axe_ContactIndex(s32 index)
{
    return Axe_ReadContactIndex(&index);
}

// Records the first contact response, then disarms the active collider banks

// and enters reverse flicker when the armed contact timer exceeds two.

void Axe_OnBodyContact(struct SceneActorBehaviorContactView *source,
                       struct SceneActorBehaviorContactView *destination, void *object)
{
    struct ChaseActor *actor = object;
    struct Axe *context = actor->base.context;
    if (SceneActorPlacement_IsUnavailable((void *)actor))
        return;
    SceneActorBehavior_ApplyContactReaction(source, destination, actor);
    if (actor->base.colliderA.responseValue == 0) {
        actor->base.colliderA.cost = destination->remaining;
        actor->base.hitResultFlags = destination->mode;
        actor->base.colliderA.responseValue = Axe_ContactResponse(destination);
    }
    if ((context->twinFlags & AXE_TWIN_ORBITING) && context->reactionCount > 2) {
        s32 i;
        u32 stride = sizeof(struct ContactCollider);
        i = 0;
        do {
            u32 attackStride = sizeof(context->twinAttack[0]);
            struct ContactCollider *attackBase = context->twinAttack;
            struct ContactCollider *attack = (void *)((u8 *)attackBase + i * attackStride);
            /* Capture the body bank record layout at this iteration. */
            typedef u8 AxeBodyRecord[stride];
            struct ContactCollider *body =
                (struct ContactCollider *)&((AxeBodyRecord *)context->twinBody)[i];
            attack->flags |= CONTACT_COLLIDER_DISABLED;
            body->flags |= CONTACT_COLLIDER_DISABLED;
            ++i;
        } while (Axe_ContactIndex(i) <= 2);
        SceneActorChase_SetControl(actor, Axe_UpdateTwinFlash, 0x2F);
        context->reactionCount = 0;
    }
}

void Axe_SetAuxiliarySpriteRenderState(struct ChaseActor *, const void *, u32);

void Axe_EmitTrailSprite(struct ChaseActor *, struct ContactPosition *, u32);

void Axe_UpdateTrailColliders(struct ChaseActor *);

void Axe_UpdateTwinAppear(struct ChaseActor *s, s32 frame);

s32 Div(s32, s32);

void Axe_UpdateTwinSplit(struct ChaseActor *actor)
{
    struct Axe *context = actor->base.context;
    struct ContactPosition difference;
    struct ContactPosition *current;
    if (SceneActorReaction_TakePrepared(actor)) {
        context->sparkStep = 0;
        context->twinOrigin = actor->base.body.position;
        context->twinOrigin.x -= 256;
        context->trailPosition = actor->base.body.position;
        context->trailAngle = 0;
        context->easeFrames = context->twinSplitFrames;
        context->twinFlags = 0;
        Axe_SetAuxiliarySpriteRenderState(actor, context->blackPalette, AXE_BLACK_TRAIL_PALETTE);
    }
    current = &context->trailPosition;
    Axe_EmitTrailSprite(actor, current, context->trailAngle);
    Axe_UpdateTrailColliders(actor);
    Vanargand_Difference(&difference, &context->twinOrigin, current);
    current->x += Div(difference.x, context->easeFrames);
    context->easeFrames--;
    if (!context->easeFrames) {
        SceneActorChase_SetControl(actor, Axe_UpdateTwinAppear, 43);
    }
}

void Axe_InitAttackTrail(struct ChaseActor *);

void Axe_CopyAuxiliaryVector(struct ChaseActor *, const struct ContactPosition *);

void ActorShadow_Enable(void *);

void Sound_PlaySong(u32);

u8 Axe_UpdateFlicker(u32 *, s32, s32, s32);

void Axe_SetAuxiliarySpriteParameters(void *, const u16 *, u32);

void Axe_UpdateTwinOrbit(struct ChaseActor *p, s32 frame);

void Axe_UpdateTwinAppear(struct ChaseActor *s, s32 frame)
{
    struct Axe *axe = s->base.context;
    u32 flags;
    if (SceneActorReaction_TakePrepared(s)) {
        Axe_InitAttackTrail(s);
        Axe_CopyAuxiliaryVector(s, &axe->twinOrigin);
        axe->flashPalette[1] = 0;
        axe->twinSprite.flags &= ~1;
        ActorShadow_Enable(axe->twinShadow);
        Axe_SetAuxiliarySpriteParameters(s, axe->blackPalette, AXE_BLACK_TRAIL_PALETTE);
        Sound_PlaySong(0x16f);
    }
    if (Axe_UpdateFlicker(&flags, frame, 10, 30)) {
        SceneActorChase_SetControl(s, Axe_UpdateTwinOrbit, 0x2c);
        Axe_SetAuxiliarySpriteParameters(s, axe->flashPalette, AXE_FLASH_PALETTE);
        Sound_PlaySong(0x16d);
    } else if (flags & 1) {
        Axe_SetAuxiliarySpriteParameters(s, axe->blackPalette, AXE_BLACK_TRAIL_PALETTE);
    } else {
        Axe_SetAuxiliarySpriteParameters(s, axe->flashPalette, AXE_FLASH_PALETTE);
    }
}

extern s16 gSineTable[];

s32 Mod(s32, s32);

s32 Math_Atan2(s32, s32);

void Axe_UpdateAttackColliderPositions(void *);

void Axe_UpdateTwinSpinAway(void);

static inline void Axe_AddPositions(struct ContactPosition *out, struct ContactPosition *a,
                                    struct ContactPosition *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

static inline s32 Axe_RandomByte(void)
{
    u32 index = (gRandomIndex + 1) & 1023;
    gRandomIndex = index;
    return *(const u8 *)&((const u16 *)RANDOM_TABLE_ADDR)[index];
}

/* Orbit the actor and its auxiliary sprite around a moving shared center. */

void Axe_UpdateTwinOrbit(struct ChaseActor *actor, s32 frame)
{
    struct Axe *data = actor->base.context;
    struct ContactPosition delta;
    struct ContactPosition *position;
    u8 entered;
    s32 difference, absolute;
    entered = SceneActorControl_TakeFlag(&actor->base.controlEntered);
    position = &actor->base.body.position;
    if (entered) {
        data->twinFlags |= AXE_TWIN_ORBITING;
        data->orbitAngle = 0;
        data->orbitRadius = 128;
        data->orbitSpeed = 4;
        data->orbitDirection = 1;
        data->orbitCenter = data->twinOrigin;
        MovementCurve_SubtractPositions(&delta, &data->orbitCenter, position);
        delta.x = Math_ShiftTowardZero(delta.x, 1);
        delta.z = Math_ShiftTowardZero(delta.z, 1);
        Axe_AddPositions(&data->orbitCenter, &data->orbitCenter, &delta);
    }
    position->x = data->orbitCenter.x +
                  Math_ShiftTowardZero(gSineTable[(data->orbitAngle + 64) & 255] * data->orbitRadius, 12);
    actor->base.body.position.z =
        data->orbitCenter.z + Math_ShiftTowardZero(gSineTable[data->orbitAngle] * data->orbitRadius, 12);
    data->twinSprite.position.x =
        data->orbitCenter.x +
        Math_ShiftTowardZero(gSineTable[(((data->orbitAngle + 128) & 255) + 64) & 255] * data->orbitRadius,
                             12);
    data->twinSprite.position.z =
        data->orbitCenter.z +
        Math_ShiftTowardZero(gSineTable[(data->orbitAngle + 128) & 255] * data->orbitRadius, 12);
    if (frame < 60) {
        data->orbitSpeed += 2;
        data->reactionCount = 0;
    } else if (frame < 180) {
        if (Mod(frame, 4) == 0) {
            if (Axe_RandomByte() <= 19) {
                {
                    s32 direction = data->orbitDirection;
                    data->orbitDirection = -direction;
                }
                Sound_PlaySong(0x169);
            }
        }
        MovementCurve_SubtractPositions(&delta, &data->orbitCenter, (void *)&gPlayers[0]->position);
        data->orbitHeading = Math_Atan2(delta.x, delta.z);
        data->reactionCount = 0;
    } else {
        if (!(data->twinFlags & AXE_TWIN_ORBIT_WIDE)) {
            if (data->orbitRadius < 512) {
                data->orbitRadius += 8;
                data->orbitSpeed -= 4;
                if (data->orbitSpeed <= 15)
                    data->orbitSpeed = 16;
            } else {
                data->orbitRadius = 512;
                data->orbitSpeed = 16;
                data->twinFlags |= AXE_TWIN_ORBIT_WIDE;
            }
        }
        MovementCurve_SubtractPositions(&delta, &data->orbitCenter, (void *)&gPlayers[0]->position);
        difference = Math_Atan2(delta.x, delta.z) - data->orbitHeading;
        if (difference > 128)
            difference -= 256;
        else if (difference < -128)
            difference += 256;
        absolute = difference;
        if (difference < 0)
            absolute = -difference;
        if (absolute > 20) {
            if (difference > 0)
                data->orbitHeading += 4;
            else
                data->orbitHeading -= 4;
        }
        data->orbitCenter.x += Math_ShiftTowardZero(gSineTable[(data->orbitHeading + 64) & 255] * 2, 12);
        data->orbitCenter.z += Math_ShiftTowardZero(gSineTable[data->orbitHeading] * 2, 12);
        if (data->twinFlags & AXE_TWIN_ORBIT_WIDE) {
            struct DisplaySequenceSprite *sprite = actor->base.drawable;
            u32 previous;
            sprite->flags |= 2;
            data->twinSprite.flags |= 2;
            previous = sprite->attribute;
            sprite->attribute = previous - 6;
            data->twinSprite.attribute += 6;
            if ((s32)previous < ((struct DisplaySequenceSprite *)actor->base.drawable)->attribute)
                Sound_PlaySong(0x169);
            if (data->twinFlags & AXE_TWIN_ORBIT_WIDE) {
                if (frame < 480)
                    data->orbitRadius--;
                else if (frame < 580)
                    data->orbitRadius += 6;
                else if (frame < 660)
                    data->orbitRadius -= 4;
                else if (frame < 740)
                    data->orbitRadius += 4;
                else if (frame > 819)
                    data->orbitRadius -= 6;
            }
        }
    }
    data->orbitAngle += Math_ShiftTowardZero(data->orbitSpeed * (s8)data->orbitDirection, 4);
    Axe_UpdateAttackColliderPositions(actor);
    if (data->twinFlags & AXE_TWIN_HIT) {
        SceneActorChase_SetControl(actor, Axe_UpdateTwinSpinAway, 0x2E);
    } else if (frame > 1000) {
        s32 i;
        u32 stride = sizeof(struct ContactCollider);
        {
            struct ContactCollider *c;
            (&actor->base.colliderB)->flags |= CONTACT_COLLIDER_DISABLED;
        }
        {
            struct ContactCollider *c;
            (&actor->base.colliderA)->flags |= CONTACT_COLLIDER_DISABLED;
        }
        i = 0;
        do {
            u32 attackStride = sizeof(data->twinAttack[0]);
            struct ContactCollider *attackBase = data->twinAttack;
            struct ContactCollider *attack = (void *)((u8 *)attackBase + i * attackStride);
            typedef u8 AxeBodyRecord[stride];
            struct ContactCollider *body =
                (struct ContactCollider *)&((AxeBodyRecord *)data->twinBody)[i];
            attack->flags |= CONTACT_COLLIDER_DISABLED;
            body->flags |= CONTACT_COLLIDER_DISABLED;
            ++i;
        } while (Axe_ContactIndex(i) <= 2);
        SceneActorChase_SetControl(actor, Axe_UpdateTwinFlash, 0x2F);
    }
}
