#include "global.h"
/* Each escalating hit adds a part, up to four. Damage doubles per active
 * part. Mummy_UpdateBurnDamage counts down these slots and the timer. */
#include "scene/actor/scene_actor_reset.h"
#include "scene/motion/scene_actor_chase_types.h"
#include "scene/areas/area_effect_link.h"
#include "engine/video/render.h"
#include "scene/collision/scene_actor_damage_visibility.h"
#include "scene/actor/scene_actor_status.h"
void SceneActorEffects_EmitRandomOffsets(struct ChaseActor *, s32, u32, s32, s32, u32);
void SceneHud_SetTimedState(u32, s32, s32, s32, s32, s32);
void DamageNumberDisplay_Show(void *, s32, u32, void *, void *, u32);
void SceneBody_StartRoute(void *, void *, int, int, int);

u8 SceneActorReaction_ApplyEscalatingHit(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;

    if (actor->base.category == MONSTER_CATEGORY_MUMMY && (actor->base.hitReactionFlags & 4)) {
        u32 test = 0x2000;
        u16 *flags2D4 = &actor->base.motionFlags;
        if (!(test & *flags2D4)) {
            u32 *flags2D0;
            u32 flags = 0x10 | *flags2D4;
            flags &= ~0xA007;
            *flags2D4 = flags;
            flags2D0 = &actor->base.statusFlags;
            {
                u32 mask = ~2;
                *flags2D0 &= mask;
            }
            {
                struct SceneActorChaseFlags16 *flags = (void *)&actor->base.reactionFlags;
                s32 mask = ~0x9CB;
                flags->value &= mask;
            }
            {
                u32 mask = ~0x4000;
                *flags2D0 &= mask;
            }
            if (group->effectConfig.activeParts <= 3) {
                SceneActorEffects_EmitRandomOffsets(actor, 1, 1, 10, 20, -1);
                group->burnDurations[group->burnCount] = 580;
                group->activeBurnSlots |= 1 << group->burnCount;
                group->burnCount++;
            }
            actor->base.reactionSoundVariant = 1u << group->effectConfig.activeParts;
            {
                u32 damage = actor->base.reactionSoundVariant;
                actor->base.health -= damage;
            }
            if (SceneActorDamage_ShouldShow(actor)) {
                struct ContactPosition offset;
                s32 h = actor->base.health;
                s32 maxh = (u16)actor->base.defaultHealth;
                s32 kind = (s16)actor->base.hudKind;
                s32 param = (s16)actor->base.hudLabel;
                SceneHud_SetTimedState(actor->base.body.id, h, maxh, kind, 1, param);
                ZeroFill8(&offset);
                if (actor->base.reactionSoundVariant || !(actor->base.hitAttributes & 0x20000))
                    DamageNumberDisplay_Show(&actor->base.colliderA,
                                             actor->base.reactionSoundVariant, 0,
                                             &actor->base.body.position, &offset, 1);
            }
            SceneBody_StartRoute(&actor->base.body, &group->homeRoute,
                                 group->homeRoute.branches[1 ^ group->homeRoute.activeBranch], 0,
                                 0);
            group->burnTimer = 600;
            ActorStatus_SetPalette(actor, actor->base.alternateOffset);
            {
                u32 bit = 0x2000000;
                actor->base.behaviorFlags |= bit;
            }
            {
                u16 timer = 6000;
                actor->base.paletteTimer = timer;
            }
            Sound_PlaySong(0x121);
            return 1;
        }
    }
    return 0;
}
