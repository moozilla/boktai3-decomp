#include "global.h"
#include "engine/engine.h"
#include "engine/video/render.h"
#include "npc/story_character/scene_character.h"
// fades the overlay palette over 128 frames then spawns a scattering player particle cloud with sound 0x5B5 and after 300 ticks restores the palette and

void Palette_InterpolateBanks(void *, void *, void *, u32, u32);
s32 DisplayAnimation_TestFinished(void *);
u32 PlayerParticleCloud_Create(void *, u32);
s32 PlayerParticleCloud_RequestStop(void);
s32 PlayerParticleCloud_ScatterAnchors(void);
void Actor_OnHiddenIdleUpdate(void);

void StoryCharacter_UpdateParticleDeparture(void *ctx, struct SceneActor *npc, s32 tick)
{
    u32 mask;
    if (npc->animationEntered) {
        npc->animationEntered = 0;
        npc->finished = 0;
        CpuSet(gPaletteBankData + 0x680, npc->workPalette, 0x04000008);
        Actor_PlayAnimationEntry(npc, 0, 2, 1, 4);
        npc->animationPhase = 0;
        npc->stateFrame = 0;
    }
    switch (npc->animationPhase) {
        case 0: {
            if (npc->stateFrame <= 0x80) {
                u8 *from = gPaletteBankData + 0x680, *to = gPaletteBankData + 0x2E80;
                Palette_InterpolateBanks(npc->workPalette, from, to, npc->stateFrame,
                                         7);
            } else {
                npc->stateFrame = 0;
                npc->animationPhase++;
                PlayerParticleCloud_Create(&npc->body.position, 1);
                PlayerParticleCloud_ScatterAnchors();
                Sound_PlaySong(0x5B5);
            }
            break;
        }
        case 1: {
            mask = 0x100;
            npc->flags |= mask;
            if (tick > 0x12C) {
                CpuSet(gPaletteBankData + 0x680, npc->workPalette, 0x04000008);
                PlayerParticleCloud_RequestStop();
                npc->finished = 1;
                {
                    void (*callback)(void) = Actor_OnHiddenIdleUpdate;
                    npc->motion = 1;
                    npc->motionCallback = callback;
                }
                npc->stateFrame = 0;
                npc->animationEntered = 1;
                npc->animationPhase = 0;
            }
            break;
        }
    }
}
