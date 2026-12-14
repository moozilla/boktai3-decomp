#include "npc/story_character/scene_character.h"
#include "scene/collision/contact_position.h"

s32 Mod(s32, s32);
struct ContactPosition *SunOrb_GetPosition(s32);
void SunOrb_BeginSlotContraction(s32);
void Sound_PlaySong(u32);
void PhantomSabata_EmitOrbParticle(struct SceneActor *);

void PhantomSabata_DissolveIntoOrb(void *context, struct SceneActor *actor, s32 frame)
{
    struct SceneCharacterEffects *effects = &actor->work.effects;
    s32 i;
    if (actor->animationEntered) {
        actor->animationEntered = 0;
        actor->finished = 0;
        effects->orbOrigin = *SunOrb_GetPosition((s16)effects->orbId);
        SunOrb_BeginSlotContraction((s16)effects->orbId);
        Sound_PlaySong(0x5ca);
        actor->animationPhase = 0;
        actor->stateFrame = 0;
    }
    if (frame <= 30) {
        if (frame <= 19 || Mod(frame, 2) == 0) {
            PhantomSabata_EmitOrbParticle(actor);
            if (frame <= 9)
                for (i = 0; i < 2; i++)
                    PhantomSabata_EmitOrbParticle(actor);
        }
    }
    if (frame > 30)
        actor->finished = 1;
}
