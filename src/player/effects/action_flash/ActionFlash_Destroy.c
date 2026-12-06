#include "player/effects/action_flash.h"
#include "global.h"
#include "engine/ram.h"
void RadialBurstEffect_DrainEnergyAndStartCue(struct ActionFlash *);
void ActionFlashBurst_RemovePrimarySprites(struct ActionFlash *);
void ActionFlashBurst_RemoveGlowSprite(struct ActionFlash *);
void RadialBurstEffect_RemoveParticles(struct ActionFlash *);
u32 ActionFlash_Destroy(struct ActionFlash *p)
{
    if (p->orbitActive && !p->suppressCleanup && !p->stop.raw)
        RadialBurstEffect_DrainEnergyAndStartCue(p);
    ActionFlashBurst_RemovePrimarySprites(p);
    ActionFlashBurst_RemoveGlowSprite(p);
    RadialBurstEffect_RemoveParticles(p);
    if (p->pending)
        gPlayerEffectPendingCount--;
}
