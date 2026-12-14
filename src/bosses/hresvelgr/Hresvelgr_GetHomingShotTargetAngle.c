#include "bosses/hresvelgr/hresvelgr_effect_entry.h"

u32 Hresvelgr_GetHomingShotTargetAngle(const struct HresvelgrEffectEntry *entry,
                                       const struct ContactPosition *target)
{
    return Math_Atan2(target->x - entry->sprite.position.x, target->z - entry->sprite.position.z);
}
