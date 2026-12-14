#include "scene/actor/scene_actor_drawable_flags.h"
#include "scene/actor/scene_actor_registry.h"
#include "engine/word_flags.h"
/* SceneActorBehavior_TickDrawableBlink: Toggles drawable visibility at age-dependent intervals and restores visibility after age 60 */
static s16 sSceneActorBlinkPeriods[3] = {8, 4, 2};
static inline u8 TestNonzero(u32 value)
{
    if (value)
        return 1;
    return 0;
}
u8 SceneActorBehavior_TickDrawableBlink(struct ChaseActor *actor, s32 age)
{
    s32 cadence = 0;
    if (age <= 30) {
        cadence = 2;
        if (age > 10)
            cadence = 1;
    }
    if (!Mod(age, sSceneActorBlinkPeriods[cadence])) {
        void *drawable;
        u32 kind;
        u32 hidden;
        u32 mask = 1;
        kind = actor->base.drawableKind;
        if (kind == 0) {
            void *base = actor->base.drawable;
            u32 flags = ((struct SceneActorAnimationSequenceDrawable *)base)->sprite.flags;
            flags &= mask;
            drawable = base;
            hidden = TestNonzero(flags);
        } else {
            void *base = actor->base.drawable;
            u32 flags = ((struct SceneActorAnimationTileDrawable *)base)->tile.flags;
            flags &= mask;
            drawable = base;
            hidden = TestNonzero(flags);
        }
        if (hidden) {
            if (!kind)
                SceneActorChase_ClearWordFlags(
                    &((struct SceneActorAnimationSequenceDrawable *)drawable)->sprite.flags, 1);
            else
                ActorStatus_ClearTileFlags((void *)((u8 *)drawable + 0x20), 1);
        } else {
            u32 mask = 1;
            if (!kind)
                WordFlags_Set(
                    mask, &((struct SceneActorAnimationSequenceDrawable *)drawable)->sprite.flags);
            else {
                struct AnimSprite *tile = (void *)((u8 *)drawable + 0x20);
                tile->flags |= mask;
            }
        }
    }
    if (age > 60) {
        ActorStatus_ClearDrawableFlags(actor, 1);
        return 1;
    }
    return 0;
}
