#include "bosses/hresvelgr/hresvelgr_motion.h"
#include "engine/ram.h"

void DirectionBurst_EmitOffset(const struct ContactPosition *, s32, s32, s32, u32, u32);

void Hresvelgr_UpdateRandomVolleyPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct ContactPosition pos;

    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 18, 2, 4);
        gHresvelgrVolleyState = 0;
        Sound_PlaySong(0x4D2);
        actor->base.reactionTimer = 0;
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame > 15) {
        if ((actor->base.reactionTimer & 3) == 0) {
            s32 spacing;
            s32 duration;
            s32 index = actor->base.reactionTimer >> 2;

            Hresvelgr_SetVolleyOrigin(&pos, &actor->base.body.position,
                                      &actor->shotOffsets[actor->side]);
            pos.y = actor->base.playerPositions[0]->y + 128;

            spacing = (Random_NextSample() >> 3) % 32 + 64;
            duration = (Random_NextSample() >> 3) % 64 + 96;
            DirectionBurst_EmitOffset(&pos, index, actor->side, spacing, index + 12, duration);
            if (index == 4)
                actor->base.actionFinished = 1;
        }
        actor->base.reactionTimer++;
    }
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}
