#include "bosses/hresvelgr/hresvelgr_motion.h"
#include "engine/ram.h"
#include "scene/actor/scene_actors.h"

s32 Anim_SetFrameDurationScale(struct AnimSprite *, u16);
void DirectionBurst_Emit(const void *origin, u32 angle, u32 speed, u32 parameter);

void Hresvelgr_UpdateAlternatingVolley(struct StateActor *state)
{
    struct HresvelgrBurstPair sequences = gHresvelgrBurstSequences;
    struct HresvelgrTravelActor *actor = (struct HresvelgrTravelActor *)state;

    if (state->actionChanged) {
        state->actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.value[actor->side], 2, 68);
        Anim_SetFrameDurationScale(&actor->animation, 8);
        gHresvelgrVolleyCount = 0;
        Sound_PlaySong(0x4D2);
    }
    SceneActorState_SetFlags(state, 0x600000);
    if (state->animationFinished) {
        struct ContactPosition pos;
        s32 i;

        Hresvelgr_SetVolleyOrigin(&pos, &actor->base.body.position,
                                  &actor->shotOffsets[actor->side]);
        Sound_PlaySong(0x3E2);
        for (i = 0; i < 4; i++) {
            s32 sample = Random_NextSample();
            s32 base = actor->side << 6;
            s32 variation = (((sample >> 3) % 9) << 4) - 64;
            s32 angle = (base + variation) & 255;
            s32 speed = (Random_NextSample() >> 3) % 16 + 8;
            s32 duration = (Random_NextSample() >> 3) % 64 + 96;

            DirectionBurst_Emit(&pos, angle, speed, duration);
        }
        if (gHresvelgrVolleyCount > 15) {
            state->actionFinished = 1;
            Anim_SetFrameDurationScale(&actor->animation, 64);
        } else {
            Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                                   sequences.value[(actor->side + gHresvelgrVolleyCount) & 1], 2,
                                   4);
            gHresvelgrVolleyCount++;
        }
    }
    Callback_InvokeActor(state, state->actionTryUpdate);
}
