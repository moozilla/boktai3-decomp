#include "bosses/hresvelgr/hresvelgr_motion.h"

/* HRESVELGR_MOVE_FLINCH: the reaction to flag 1 (flinchDamage passed flinchThreshold,
 * Hresvelgr_ApplyContactDamage). Knocked back on a cosine-shaped velocity for four loops of
 * the animation, with flags 4 and 8 set (flag 4 turns the body colliders off in
 * Hresvelgr_UpdateCollisionPresentation). */
void Hresvelgr_UpdateFlinch(struct HresvelgrTravelActor *actor, s32 tick)
{
    struct HresvelgrTravelActor *self = actor;
    if (actor->base.actionChanged)
        Hresvelgr_StartMotionBurst(self);
    Hresvelgr_SetFlags(actor, 12);
    Hresvelgr_SetCosineScaledVelocity(self, 24, tick << 2);
    if (actor->base.animationCompletions > 3)
        actor->base.actionFinished = 1;
}
