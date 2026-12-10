#include "global.h"
#include "engine/math/scene_vec_polar.h"
#include "link/wireless/scene_pool.h"
#include "scene/actor/actor_stats.h"
#include "scene/collision/spatial_entry.h"

enum { WIRELESS_KNOCKBACK_PENDING = 1 };

s32 Math_Atan2(s32, s32);
void SceneMotion_PlayKindSound(struct SpatialEntry *);

static inline u8 WirelessObj_HasPendingKnockback(struct ActorStats *actor)
{
    u32 mask = WIRELESS_KNOCKBACK_PENDING;
    if (actor->damageFlags & mask)
        return TRUE;
    return FALSE;
}

static inline bool32 WirelessObj_IsDamageCategory(u32 category, u32 expected)
{
    if (category == expected)
        return TRUE;
    return FALSE;
}

void WirelessObj_ApplyKnockback(void *owner, struct SpatialEntry *contact)
{
    struct ActorStats *actor = owner;
    struct {
        struct ScenePoolVec32 target;
        struct ScenePoolVec32 self;
        struct ScenePoolVec32 delta;
    } positions;
    struct SceneVec velocity;
    s32 angle;
    s32 durationScale;

    if (!WirelessObj_HasPendingKnockback(actor)) {
        if (contact->mask == 7) {
            actor->damageTimer = 0;
        } else if (WirelessObj_IsDamageCategory(contact->category, 4) ||
                   WirelessObj_IsDamageCategory(contact->category, 3)) {
            actor->damageTimer = 0;
        } else {
            u8 damageFlags;

            actor->pendingDamage = contact->kind;
            actor->damageType = contact->mask;
            damageFlags = WIRELESS_KNOCKBACK_PENDING;
            damageFlags |= actor->damageFlags;
            actor->damageFlags = damageFlags;

            positions.self.x = actor->contactPosition.x + actor->contactOffset.x;
            positions.self.y = actor->contactPosition.y + actor->contactOffset.y;
            positions.self.z = actor->contactPosition.z + actor->contactOffset.z;
            positions.target.x = contact->position.x + contact->offset.x;
            positions.target.y = contact->position.y + contact->offset.y;
            positions.target.z = contact->position.z + contact->offset.z;
            positions.delta.x = positions.self.x - positions.target.x;
            positions.delta.y = positions.self.y - positions.target.y;
            positions.delta.z = positions.self.z - positions.target.z;
            angle = Math_Atan2(positions.delta.x, positions.delta.z);
            angle = (angle >> 5) << 5;
            SceneVec_SetPolarXZ(&velocity, angle, contact->parameter);
            durationScale = actor->secondary.config[0] >> 1;
            actor->knockback.forward = velocity.x << 10;
            actor->knockback.lateral = velocity.z << 10;
            actor->knockbackTimer = 60 - durationScale;
            if (actor->knockbackTimer < 10)
                actor->knockbackTimer = 10;
            if ((u32)(angle - 10) > 0xEC) {
                actor->motion.forward += 0x3000;
            } else {
                actor->motion.forward -= 0x100;
                actor->boost = 0;
            }
        }
    }
    SceneMotion_PlayKindSound(contact);
}
