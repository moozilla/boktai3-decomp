#include "player/effects/action_flash.h"
#include "global.h"
#include "engine/ram.h"
void PaletteTransition_UpdateOwnerFade(struct ActionFlash *);
void PlayerEffect_UpdatePhaseCallback(struct ActionFlash *);
void CallbackGroup_UpdateActive(struct ActionFlash *);
u32 ActionFlash_Update(struct ActionFlash *p)
{
    if (p->owner->state == 4) {
        p->stop.fields.stopped = 1;
        return 0;
    }
    if (p->pending) {
        gPlayerEffectPendingCount--;
        p->pending = 0;
    }
    PaletteTransition_UpdateOwnerFade(p);
    PlayerEffect_UpdatePhaseCallback(p);
    CallbackGroup_UpdateActive(p);
    if (!p->fade.active && !p->orbitActive && !p->emitter.particlesActive)
        Task_Kill(p);
}
