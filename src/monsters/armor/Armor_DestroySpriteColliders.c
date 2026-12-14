#include "global.h"
#include "engine/engine.h"
#include "monsters/armor/armor_part_queue.h"

/* Remove each part's sprite and body collider. The attack collider at 0x48 is not removed
 * here. */
void Armor_DestroySpriteColliders(struct ArmorLaunchGroup *group)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        Sprite_Remove(&group->parts[i]);
        Collider_Remove(&group->parts[i].bodyCollider);
    }
}
