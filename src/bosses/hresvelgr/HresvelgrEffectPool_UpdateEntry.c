#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "bosses/hresvelgr/motion_entry_layout.h"
#include "engine/engine.h"
#include "engine/math/random.h"
#include "engine/video/display_sequence_step.h"
#include "scene/motion/contact_position_motion.h"

struct ContactPosition *Player_GetEffectivePosition(u32);
s32 Mod(s32, s32);
struct MotionEntry *HresvelgrMotion_CreateConfigured(struct ContactPosition *, u32, u32, u32, u32,
                                                     u32);

void HresvelgrEffectPool_UpdateEntry(struct HresvelgrEffectManager *pool,
                                     struct HresvelgrEffectEntry *entry)
{
    s32 reverse = 0;
    u32 direction;

    if (entry->frame % entry->homingInterval == 0) {
        s32 target = Hresvelgr_GetHomingShotTargetAngle(entry, Player_GetEffectivePosition(0));
        s32 diff = (target - entry->heading) % 256u;

        if (diff > 128) {
            diff = 255 - diff;
            reverse = 1;
        }
        diff >>= entry->turnShift;
        entry->heading = (reverse == 1 ? entry->heading - diff : entry->heading + diff) % 256u;
    }

    ContactPosition_SetPolarOffset(&entry->velocity, entry->heading, entry->speed);
    ContactPosition_AddOffset(&entry->sprite.position, &entry->sprite.position, &entry->velocity);
    DisplaySequence_StepSprite(&entry->sprite, &entry->animation);
    Collider_SetPosition(&entry->collider, &entry->sprite.position, 0);
    direction = 0;
    entry->collider.direction = direction;
    Collider_Refresh(&entry->collider);

    if (entry->trailCount < 4 && entry->frame % 32 == 0) {
        s32 index = Mod((Random_NextSample() >> 3) & 15, 4);
        const u32 angularSteps[] = {8, 4, 2, 12};
        s32 height = ((Random_NextSample() >> 3) & 127) + 64;

        entry->trails[entry->trailCount] = HresvelgrMotion_CreateConfigured(
            &entry->sprite.position, index, height, 96, angularSteps[index], 200);
        entry->trailCount++;
    }

    if (entry->lifetime)
        entry->lifetime--;
    if (entry->lifetime < (entry->initialLifetime >> 3))
        entry->sprite.flags |= DISPLAY_SPRITE_HIDE_ODD_PHASE;
    if (!(entry->lifetime & 31)) {
        entry->homingInterval =
            entry->homingInterval > 2 ? entry->homingInterval - 1 : entry->homingInterval;
        entry->speed++;
        if (entry->turnShift > 2)
            entry->turnShift >>= 1;
    }

    if (!entry->lifetime)
        EffectEntry_Release(entry);
}
