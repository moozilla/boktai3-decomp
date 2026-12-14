#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "bosses/hresvelgr/motion_entry_layout.h"
#include "engine/math/random.h"
#include "scene/actor/scene_actors.h"
#include "scene/motion/contact_position_motion.h"
#include "scene/terrain/terrain_sampling.h"

s32 Player_IsSlotInActionTwelveOrThirtyEight(s32);
void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, struct AnimSprite *,
                            struct AnimSpriteResource *, u32, u32, u32);
s32 Anim_SetFrameDurationScale(struct AnimSprite *, u16);
void Bestiary_UnlockEntry(u32);
s32 ScalarApproach_StepQuarter(s32, s32);

static inline void Hresvelgr_RecordDefeat(struct StateActor *state)
{
    struct HresvelgrTravelActor *actor = (struct HresvelgrTravelActor *)state;

    Bestiary_UnlockEntry(0);
    Bestiary_UnlockEntry(3);
    Bestiary_UnlockEntry(78);
    SceneActors_RunSecondEventScript(state, &actor->animation.position);
}

void Hresvelgr_PlayDefeatSequence(struct StateActor *state, int tick)
{
    s32 height;
    s32 i;
    struct HresvelgrTravelActor *actor = (struct HresvelgrTravelActor *)state;
    struct BossActionState *action = &actor->action;

    if (state->actionChanged) {
        state->actionChanged = 0;
        ActionState_Reset(action);
    }

    switch (action->state) {
        case 0:
            if (!action->frame) {
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 15, 1, 0);
                action->frame++;
                Sound_PlaySong(0x4CF);
            } else if (state->animationCompletions > 8 &&
                       !Player_IsSlotInActionTwelveOrThirtyEight(0)) {
                SceneActors_RunFirstEventScript(state, &actor->animation.position);
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 20, 1, 0);
                Sound_PlaySong(0x3E2);
                ActionState_AdvanceState(action);
            }
            break;

        case 1: {
            s32 step = action->frame / 30;
            if (step == 8) {
                ActionState_AdvanceState(action);
                Anim_SetFrameDurationScale(&actor->animation, 64);
                break;
            }
            /* Every 30 frames, aim a quarter of the way toward (0xB54, 0xB54).
             * The state target is the current body position. */
            if (action->frame % 30 == 0) {
                s32 x = ScalarApproach_StepQuarter(state->target.x, 0xB54);
                s32 z = ScalarApproach_StepQuarter(state->target.z, 0xB54);
                Hresvelgr_SetTravelVector(&actor->target, x, 0, z);
                ContactPosition_Set(&actor->delta, (actor->target.x - state->target.x) / 30,
                                    60 / (step + 1), (actor->target.z - state->target.z) / 30);
                Anim_SetFrameDurationScale(&actor->animation, (step + 1) * 24 + 64);
                if (step == 7)
                    Anim_SetKeyframes(&actor->animation, &actor->animationData, 20, 3, 0);
            } else {
                SceneActors_Body(state)->motion = actor->delta;
                if (actor->delta.y > 0)
                    actor->delta.y--;
                if (step == 7)
                    SceneActorState_SetFlags(state, 0x800000);
            }

            if (action->frame % ((step + 1) * 4) == 0) {
                struct ContactPosition delta, position;
                s32 sampleX = Random_NextSample();

                ContactPosition_Set(&delta, (sampleX >> 3) % 32 - 16, actor->delta.y,
                                    (Random_NextSample() >> 3) % 32 - 16);
                /* These draws are in X, Y, Z order on agbcc and Clang. */
                ContactPosition_Set(
                    &position, (Random_NextSample() >> 3) % 256 - 128 + actor->animation.position.x,
                    (Random_NextSample() >> 3) % 128 + actor->animation.position.y,
                    (Random_NextSample() >> 3) % 256 - 128 + actor->animation.position.z);
                HresvelgrMotion_CreateWithDelta(&position, &delta, (Random_NextSample() >> 3) % 4,
                                                64);
            }
            if (state->animationFinished)
                Sound_PlaySong(0x3D9);
            action->frame++;
            break;
        }

        case 2: {
            if (!action->frame) {
                SceneActors_StartUnmirroredAnimation(state, &actor->animation,
                                                     (int)&actor->animationData, 21, 1, 0);
                action->frame++;
                Sound_PlaySong(0x3DD);
            }
            height = Terrain_SampleHeight(&SceneActors_Body(state)->position);
            if (state->target.y < height) {
                Sound_PlaySong(0x3DF);
                for (i = 0; i < 2; i++) {
                    struct ContactPosition position;
                    s32 sampleX = Random_NextSample();

                    ContactPosition_Set(&position, (sampleX >> 3) % 1024 - 512, 0,
                                        -((Random_NextSample() >> 3) % 256));
                    ContactPosition_AddOffset(&position, &position,
                                              &SceneActors_Body(state)->position);
                    ImpactBurst_EmitBurst(&position, 7, 0, 64, 4, 4, 4, 4);
                }
                if (action->frame == 1)
                    SceneActors_StartUnmirroredAnimation(state, &actor->animation,
                                                         (int)&actor->animationData, 22, 2, 0);
                state->target.y = height;
                if (action->frame <= 3) {
                    action->frame++;
                    actor->delta.y = 32 / action->frame;
                } else {
                    /* The last bounce writes the ground height a second time. */
                    state->target.y = height;
                    ActionState_AdvanceState(action);
                    break;
                }
            }
            SceneActors_Body(state)->motion = actor->delta;
            actor->delta.y--;
            if (!(tick & 7) && action->frame == 1)
                ImpactBurst_EmitBurst(&SceneActors_Body(state)->position, 2, 0, 64, 8, 8, 4, 4);
            break;
        }

        case 3:
            if (++action->frame > 8) {
                ActionState_AdvanceState(action);
                Hresvelgr_RecordDefeat(state);
            }
            break;

        case 4:
            state->actionFinished = 1;
            break;
    }

    Hresvelgr_ClearPendingHits(actor);
    SceneActorState_SetFlags(state, 14);
}
