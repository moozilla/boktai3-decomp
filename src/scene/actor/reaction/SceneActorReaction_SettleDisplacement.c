#include "global.h"
// confidence=low: settles reaction displacement and restores normal actor control.
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/motion/scene_actor_displacement.h"
#include "scene/motion/scene_actor_knockback.h"
#include "engine/video/display_sequence.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_chase_shared.h"

void SceneActorAttachment_ReplaceResponseSlot(void *, u8, u8, u8);

void SceneActorReaction_SettleDisplacement(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    s32 counter;
    if (SceneActorReaction_TakePrepared(actor)) {
        u32 category = actor->base.category;
        actor->base.body.direction = (((actor->base.body.direction + 32) >> 6) & 3) << 6;
        SceneActorAnimation_SelectDirectionalEntry(&actor->base, 6);
        if (!SceneActorChase_StatusFlags(actor, 2)) {
            if (SceneActorChase_StatusFlags(actor, 1)) {
                SceneActorAttachment_ReplaceResponseSlot(actor, 3, 2, category);
                SceneActorChase_ClearStatusFlags(actor, 1);
            } else
                SceneActorAttachment_ReplaceResponseSlot(actor, 3, 0, category);
            SceneActorChase_SetStatusFlags(actor, 2);
            switch (category) {
                case MONSTER_CATEGORY_GHOUL:
                    Sound_PlaySong(237);
                    break;

                case MONSTER_CATEGORY_MUMMY:
                    Sound_PlaySong(254);
                    break;

                case MONSTER_CATEGORY_GOLEM:
                    SceneActorPlacement_PlayVariantEventSound(&actor->base, 2);
                    break;

                case MONSTER_CATEGORY_VORN:
                    Sound_PlaySong(460);
                    break;

                case MONSTER_CATEGORY_SKELETON:
                case MONSTER_CATEGORY_SKELETON_GUARD:
                case MONSTER_CATEGORY_SKELETON_ARMED:
                    Sound_PlaySong(316);
                    break;

                case MONSTER_CATEGORY_DOG:
                    Sound_PlaySong(316);
                    break;
            }
        }
        SceneActorKnockback_ResetMotion(actor, group);
    }
    if (!actor->base.drawableKind) {
        struct DisplaySequenceState *status =
            &((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sequence;
        if (status->index == 2 && status->elapsed == (status->duration != 0) &&
            status->duration != 1)
            status->elapsed = 0;
    }
    counter = (s16)actor->base.attachmentTimer;
    SceneActorKnockback_UpdateReaction(actor, counter);
    if (SceneActorDisplacement_Step(&actor->base) && counter <= 0) {
        SceneActorKnockback_ResumeControl(actor, group);
        SceneActorKnockback_UpdateCollision(actor);
    }
}
