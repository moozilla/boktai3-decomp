#include "global.h"
#include "scene/collision/contact_actor.h"
#include "scene/motion/scene_actor_turn.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
void Collision_CalculateDamageResponse(void *, void *);
void PlayerStats_AddContactHundredths(void *, void *, u32);
s32 Math_Atan2(s32, s32);
void Hresvelgr_OnBodyContact(struct ContactCollider *a, struct ContactCollider *b,
                             struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *saved = actor;
    u32 mask;
    u32 flags;
    if (actor->recoveryFrames == 0) {
        s32 magnitude, shift;
        u32 mask;
        Collision_CalculateDamageResponse(a, b);
        magnitude = b->cost;
        shift = actor->bodyDamageShift;
        actor->bodyHitDamage = magnitude >= 0 ? magnitude >> shift : -(-magnitude >> shift);
        actor->bodyHitFlags = a->reactionFlags;
        if (SceneActorTurn_Flags(&a->flags, 0x100))
            actor->hitDirection = a->direction;
        else
            actor->hitDirection = Math_Atan2(b->x - a->x, b->z - a->z);
        mask = a->statRewardFlags;
        saved->base.hitStatRewardFlags = mask;
        flags = a->reactionFlags;
        saved->base.hitReactionFlags = flags;
        PlayerStats_AddContactHundredths(a, b, saved->base.contactHundredths);
        mask = 0x20;
        if (a->reactionFlags & mask)
            actor->sparksPending = 1;
        actor->debrisPending = 1;
        actor->invulnerabilityTimer = a->responseValue;
        PlayerStats_AddContactHundredths(a, b, actor->hitContactHundredths);
    }
}
