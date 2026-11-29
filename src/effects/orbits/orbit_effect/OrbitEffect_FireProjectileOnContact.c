#include "global.h"
#include "effects/projectiles/projectile_config.h"
#include "scene/collision/contact_collider.h"

/* The projectile task whose hit reflects a shot back at the player. */
struct OrbitProjectileOwner {
    u8 unk_000[0x1A8];
    s32 entry;
};
s32 Math_Atan2(s32, s32);
struct ContactPosition *Player_GetEffectivePosition(u32);

void OrbitEffect_FireProjectileOnContact(struct ContactCollider *contact)
{
    struct Task4E01Params params;
    struct ContactPosition origin, target;
    struct ContactPosition *source;
    struct ContactPosition *originPtr;
    struct ContactPosition *targetPtr;
    struct OrbitProjectileOwner *owner = contact->owner;
    u8 direction;

    if ((contact->contactFlags & 1) && (contact->statRewardFlags & 0x210) == 0x10 &&
        !(contact->reactionFlags & 0x100)) {
        source = ProjectileTask_GetEntryPosition(owner->entry);
        originPtr = &origin;
        *originPtr = *source;
        ProjectileTask_RemoveEntry(owner->entry);
        source = Player_GetEffectivePosition(0);
        targetPtr = &target;
        *targetPtr = *source;
        targetPtr->y += 128;
        direction = Math_Atan2(targetPtr->x - originPtr->x, targetPtr->z - originPtr->z);
        Projectile_InitializeParams(&params);
        Projectile_SetFlightParams(&params, 0x8000, 90, direction, 24);
        Projectile_SetTypeAndElement(&params, 1, 6);
        Projectile_Spawn(&params, originPtr);
    }
}
