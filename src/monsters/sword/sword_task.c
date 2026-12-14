#include "monsters/sword/sword_task.h"
#include "player/defeat_rewards.h"
#include "scene/actor/scene_actor_placement.h"
#include "system/game_state/game_state_flags.h"
#include "scene/motion/contact_position_motion.h"
#include "scene/actor/scene_actor_record.h"
#include "scene/actor/scene_actor_defeats.h"
#include "scene/terrain/terrain_collision.h"
#include "player/target_registry/target_registration.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_reset.h"
#include "monsters/ivy/ivy_phase.h"
#include "monsters/ivy/ivy.h"
#include "engine/math/math_shift.h"
#include "monsters/sword/phase_object.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_reaction.h"
#include "engine/engine.h"
#include "engine/math/scene_vec.h"
#include "engine/video/display_sequence_inline.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/motion/scene_actor_terrain.h"
#include "gba/macro.h"
#include "gba/syscall.h"
#include "player/player.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "system/game_state/game_state.h"
#include "scene/actor/scene_actor_behavior.h"
#include "script/script_utility.h"
#include "engine/runtime.h"
#include "scene/actor/scene_actor_defeat_effects.h"
#include "debug.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_registry.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/collision/scene_body_api.h"
#include "scene/actor/scene_actor_init_dispatch.h"
#include "monsters/scene_actor_init_group.h"
#include "engine/video/render.h"
#include "engine/engine_globals.h"
#include "monsters/scene_actor_init_primitives.h"
#include "monsters/scene_actor_init_graphics.h"
#include "scene/actor/scene_actor_init_actor.h"
#include "engine/math/movement_curve.h"

/* The Sword task's shared steps: its red pulse, armor colliders, bobbing and approach (080F1C08..080F2700;
 * the tail of the old ivy.c). */

void Sound_PlaySong(u32);
s32 Div(s32, s32);
s32 Mod(s32, s32);
void Collider_SetPosition(void *, void *, u32);
s32 Callback_InvokeActor(void *, void *);
void AnimData_SelectPaletteBank(void *, s32);

s32 Sword_RampColorRed(struct PhaseObject *actor);

s32 Sword_InitColorTransition(struct PhaseObject *p)
{
    p->green = (p->color >> 5) & 0x1f;
    p->blue = (p->color >> 10) & 0x1f;
    p->phaseUpdate = Sword_RampColorRed;
#ifdef UBFIX
    // falls off the end with r0 still p (the argument); Sword_WaitForPrimaryActionCompletion tests the
    // low byte, so on hardware the first color step already counts as a completed pulse
    return (s32)p;
#endif
}

s32 Sword_RampColorRedHigh(struct PhaseObject *);

s32 Sword_RampColorRed(struct PhaseObject *actor)
{
    actor->red = Div(actor->pulseTimer << 4, actor->pulseDuration);
    if (actor->pulseTimer++ == actor->pulseDuration) {
        actor->phaseUpdate = Sword_RampColorRedHigh;
        actor->pulseTimer = 0;
    }
    actor->color = (actor->blue << 10) | (actor->green << 5) | actor->red;
    return 0;
}

s32 Sword_UpdateRedBrightening(struct PhaseObject *p);

s32 Sword_RampColorRedHigh(struct PhaseObject *actor)
{
    actor->red = Div(actor->pulseTimer << 3, actor->pulseDuration) + 0x10;
    if (actor->pulseTimer++ == actor->pulseDuration) {
        actor->phaseUpdate = Sword_UpdateRedBrightening;
        actor->pulseTimer = 0;
    }
    actor->color = (actor->blue << 10) | (actor->green << 5) | actor->red;
    return 0;
}

static inline u16 color(struct PhaseObject *p)
{
    return ((u32)p->blue << 10) | ((u32)p->green << 5) | (u32)p->red;
}

s32 Sword_LowerColorRedPeak(struct PhaseObject *actor);

s32 Sword_WaitForColorRelease(struct PhaseObject *s);

s32 Sword_UpdateRedBrightening(struct PhaseObject *p)
{
    p->red = Div(p->pulseTimer * 7, p->pulseDuration) + 24;
    if (p->pulseTimer++ == p->pulseDuration) {
        if (p->pulseMode == 0)
            p->phaseUpdate = Sword_LowerColorRedPeak;
        else
            p->phaseUpdate = Sword_WaitForColorRelease;
        p->pulseTimer = p->pulseDuration;
    }
    p->color = (p->blue << 10) | (p->green << 5) | p->red;
    return 0;
}

s32 Sword_FadeRed(struct PhaseObject *p);

s32 Sword_LowerColorRedPeak(struct PhaseObject *actor)
{
    actor->red = Div(actor->pulseTimer * 7, actor->pulseDuration) + 24;
    if (--actor->pulseTimer == -1) {
        actor->phaseUpdate = Sword_FadeRed;
        actor->pulseTimer = actor->pulseDuration;
    }
    actor->color = (actor->blue << 10) | (actor->green << 5) | actor->red;
    return 0;
}

s32 Sword_FinishRedFade(struct PhaseObject *p);

s32 Sword_FadeRed(struct PhaseObject *p)
{
    p->red = Div(p->pulseTimer * 8, p->pulseDuration) + 16;
    if (--p->pulseTimer == -1) {
        p->phaseUpdate = Sword_FinishRedFade;
        p->pulseTimer = p->pulseDuration;
    }
    p->color = (p->blue << 10) | (p->green << 5) | p->red;
    return 0;
}

s32 Sword_InitColorTransition(struct PhaseObject *p);

s32 Sword_FinishRedFade(struct PhaseObject *p)
{
    s32 finished;
    p->red = Div(p->pulseTimer * 16, p->pulseDuration);
    if (--p->pulseTimer != -1) {
        p->color = (p->blue << 10) | (p->green << 5) | p->red;
        finished = 0;
    } else {
        p->phaseUpdate = Sword_InitColorTransition;
        p->pulseTimer = 0;
        p->color = (p->blue << 10) | (p->green << 5) | p->red;
        finished = 1;
    }
    return finished;
}

s32 Sword_WaitForColorRelease(struct PhaseObject *s)
{
    s32 r;
    if (s->pulseMode)
        r = 1;
    else {
        s->phaseUpdate = Sword_LowerColorRedPeak;
        r = 0;
    }
    return r;
}

/* Split the RGB555 color at 0xD32 into its 5-bit channels at 0xCC4..0xCC6.
   The original is declared to return a value but has no return statement:
   r0 stays live to the end, so the argument is copied out of it and the
   epilogue pops into r1. */

u32 Sword_UnpackColor(struct PhaseObject *p)
{
    p->red = p->color & 0x1F;
    p->green = (p->color >> 5) & 0x1F;
    p->blue = (p->color >> 10) & 0x1F;
}

static s32 sArmorPrimaryColliderOffsets[] = {-200, -60, 40};

// scope shape 2 (differences once low registers are set aside)

// confidence=low: places the primary collider at the actor position offset by a table value.

void Sword_PlacePrimaryCollider(struct PhaseObject *actor)
{
    struct ContactPackedVector position;
    s32 slot = Mod(actor->frame, 3);
    const s16 *x = &actor->position.x;
    const s32 *table = sArmorPrimaryColliderOffsets;
    const s32 *radius = table + slot;

    position.x = *x + *radius;
    position.y = actor->target->position.y + 220;
    position.z = actor->position.z + *radius;
    Collider_SetPosition(&actor->colliderB, &position, 0);
}

// confidence=low: trigonometric offsets position the main and four paired part colliders.

extern s16 gSineTable[];

static s32 sArmorOrbitColliderRadii[] = {40, 120, 180};

s32 Collider_Refresh(void *);

void Sword_UpdateOrbitingColliders(struct PhaseObject *actor)
{
    struct ContactPackedVector position;
    const s32 *radius;
    s32 i;
    s32 slot;
    s32 cosine;
    const s32 *table;
    actor->orbitAngle = 28 - actor->rotation;
    slot = Mod(actor->frame, 3);
    cosine = gSineTable[(actor->orbitAngle + 64) & 255];
    table = sArmorOrbitColliderRadii;
    radius = table + slot;
    position.x = ((cosine * *radius) >> 12) + actor->position.x;
    position.y = actor->target->position.y + 220;
    position.z = ((*radius * gSineTable[actor->orbitAngle]) >> 12) + actor->position.z;
    Collider_SetPosition(&actor->colliderA, &position, 0);
    Collider_SetPosition(&actor->colliderB, &position, 0);
    if (!(actor->colliderA.flags & 4))
        Collider_Refresh(&actor->colliderA);
    for (i = 0; i <= 3; i++) {
        const s32 *loopRadius;
        u8 *angle = &actor->orbitAngle;
        const s16 *trig = gSineTable;
        u16 *point;
        loopRadius = &table[slot];
        point = (void *)&position;
        point[0] =
            actor->entries[i].presentation.x + Div(trig[(*angle + 64) & 255] * *loopRadius, 4096);
        point[1] = actor->target->position.y + 220;
        point[2] = actor->entries[i].presentation.z + Div(trig[*angle] * *loopRadius, 4096);
        Collider_SetPosition(&actor->memberCollidersB[i], &position, 0);
        if (!(actor->memberCollidersA[i].flags & 4)) {
            Collider_Refresh(&actor->memberCollidersA[i]);
            Collider_SetPosition(&actor->memberCollidersA[i], &position, 0);
        }
    }
}

/* Sword_UpdatePartColliders: same as Armor_UpdatePartColliders but the scene comes from the owner at +0x160 (provisional name) */

struct ArmorPart {
    u8 pad0[0x1C];
    s16 x, y, z;
    u8 pad22[0x26];
    u8 collider48[6];
    u16 flags4E;
    u8 pad50[0x4C];
    u8 collider9C[0xC4];
    struct {
        u8 pad[0x60];
        struct ArmorSceneUpdatePartColliders_080F2260 *scene;
    } *owner;
};

struct ArmorSceneUpdatePartColliders_080F2260 {
    u8 pad0[0x32];
    s16 height;
};

void Sword_UpdatePartColliders(struct ArmorPart *p)
{
    struct ContactPosition position;
    struct ContactPosition delta;
    delta.y = p->owner->scene->height + 220 - p->y;
    delta.x = delta.z = (delta.y * 724) >> 10;
    position.x = p->x + delta.x;
    position.y = p->y + delta.y;
    position.z = p->z + delta.z;
    Collider_SetPosition(p->collider9C, &position, 0);
    Collider_SetPosition(p->collider48, &position, 0);
    if (!(p->flags4E & 4))
        Collider_Refresh(p->collider48);
}

void Sword_OnDestroy(void)
{
}

#define ColorPulse_UpdateHitFlash Sword_UpdateBodyPaletteRestore

void Sword_UpdateBodyPaletteRestore(void);

void Collision_CalculateDamageResponse(void *, void *);

void PlayerStats_AddContactHundredths(void *, void *, s32);

void Sword_ApplyContact(struct ContactCollider *a, struct ContactCollider *b,
                             struct PhaseObject *p)
{
    if (p->update == Sword_UpdateDefeatBurst)
        return;
    if (p->colliderB.responseValue) {
        if (p->damageKind) {
            b->cost = 0;
            b->costFlags = 0;
        }
    } else {
        Collision_CalculateDamageResponse(a, b);
        b->responseValue = a->responseValue;
        if (!p->hitUpdate) {
            if (b->cost || (a->reactionFlags & 0x40)) {
                u32 source = a->statRewardFlags;
                p->hitResponseD60 = source;
                p->hitResponseD64 = a->reactionFlags;
                p->hitResponseD68 = a->contactFlags;
                p->flashTimer = 8;
                p->hitUpdate = (void *)Sword_UpdateBodyPaletteRestore;
                AnimData_SelectPaletteBank(p->damageAnimation, p->damagePalette);
                PlayerStats_AddContactHundredths(a, b, p->contactReward);
            }
        }
        if (b->cost)
            Sound_PlaySong(318);
        else
            Sound_PlaySong(400);
        {
            u16 *velocity = (u16 *)&p->offsetX;
            if (p->groupMode.mode == SWORD_MODE_INACTIVE) {
                p->driftX = -*velocity * 4;
                p->driftZ = -(u16)p->offsetZ * 4;
            }
        }
        p->damage = b->cost;
        p->damageKind = b->costFlags;
    }
}

void Sword_InitBobbing(struct PhaseObject *s)
{
    s->offsetX = 0;
    s->unknown66 = 0;
    s->offsetZ = 0;
    s->scatterStepX = 0;
    s->unknown6E = 1;
    s->scatterStepZ = 0;
    s->bobbingTimer = 0x14;
}

void Sword_UpdateBobbing(struct PhaseObject *s)
{
    if ((s->bobbingTimer & 3) == 0)
        s->unknown66 += s->unknown6E;
    if (--s->bobbingTimer == 0) {
        s->unknown6E = -s->unknown6E;
        s->bobbingTimer = 0x28;
    }
    s->position.y += s->unknown66;
}

u32 Terrain_GetHeightAt(void *);

void Sword_UpdateGroundHeight(struct PhaseObject *s)
{
    if ((s32)s->frame > 7)
        s->landingHeight = (u16)Terrain_GetHeightAt(&s->position);
}

void Sword_UpdateAnchorApproach(struct PhaseObject *actor);

void Sword_WaitForRetarget(struct PhaseObject *p)
{
    if (--p->scatterDelay == 0) {
        p->scatterDelay = 300;
        p->retarget = (void *)Sword_UpdateAnchorApproach;
    }
}

// confidence=low: approaches the scene anchor, then restores retarget control on expiry.

s32 Math_Atan2(s32, s32);

void Sword_UpdateOrbitingMembers(void);

void Sword_WaitForRetarget(struct PhaseObject *p);

void Sword_UpdateAnchorApproach(struct PhaseObject *actor)
{
    s32 x, z;
    actor->goal.x = actor->target->position.x;
    actor->goal.y = actor->target->position.y;
    actor->goal.z = actor->target->position.z;
    actor->delta.x = actor->goal.x - actor->position.x;
    actor->delta.y = actor->goal.y - actor->position.y;
    actor->delta.z = actor->goal.z - actor->position.z;
    actor->targetAngle = Math_Atan2(actor->delta.x, actor->delta.z);
    x = gSineTable[(actor->targetAngle + 64) & 255];
    z = gSineTable[actor->targetAngle];
    actor->offsetX = Math_ShiftTowardZero(x, 10);
    actor->offsetZ = Math_ShiftTowardZero(z, 10);
    actor->position.x += actor->offsetX + actor->driftX;
    actor->position.z += actor->offsetZ + actor->driftX;
    actor->driftX = Math_ShiftTowardZero(actor->driftX, 1);
    actor->driftZ = Math_ShiftTowardZero(actor->driftZ, 1);
    if (--actor->scatterDelay == 0) {
        actor->scatterDelay = 300;
        PhaseObject_EnterMode(actor, 1, SWORD_MODE_ORBIT);
        actor->update = (void *)Sword_UpdateOrbitingMembers;
        actor->retarget = Sword_WaitForRetarget;
    }
}

void Sword_PrepareTargetDash(void);

void Sword_WaitForPrimaryActionCompletion(struct PhaseObject *s)
{
    void *update = s->phaseUpdate;
    if (update != 0) {
        if ((u8)Callback_InvokeActor(s, update) != 0)
            s->actionCompletions++;
    }
    if (s->actionCompletions > 1) {
        s->actionCompletions = 0;
        s->transition = (void *)Sword_PrepareTargetDash;
    }
}
