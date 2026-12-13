#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "engine/ram.h"
#include "effects/shadows/scaled_shadow.h"
#include "scene/motion/contact_position_motion.h"

void HresvelgrEffectPool_AllocateEntry(const struct ContactPosition *position, s32 angle, s32 speed,
                                       s32 interval)
{
    struct HresvelgrEffectManager *pool = gEffectPoolManager;
    struct HresvelgrEffectEntry *entry = HresvelgrEffectPool_FindIdleActiveEntry();

    if (entry) {
        pool->activeCount++;
        entry->sprite.position = *position;
        entry->speed = speed;
        entry->heading = angle;
        entry->homingInterval = interval;
        ContactPosition_SetPolarOffset(&entry->velocity, angle, speed);
        entry->initialLifetime = 191;
        entry->lifetime = 191;
        entry->frame = 0;
        entry->trailCount = 0;
        entry->turnShift = 16;
        Anim_SetSequence(&entry->animation, pool->sequence, 3, 0, 0);
        entry->sprite.flags &= ~(1 | DISPLAY_SPRITE_HIDE_ODD_PHASE);
        ScaledShadow_Enable(&entry->shadow);
    }
}
