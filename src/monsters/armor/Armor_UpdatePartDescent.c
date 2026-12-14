#include "global.h"
#include "monsters/armor/armor_part_queue.h"
void Armor_UpdatePartRebound(struct ArmorLaunchPart *);
void ScaledShadow_Destroy(u8 *);
void Sound_PlaySongChecked(u32);
void Armor_UpdatePartDescent(struct ArmorLaunchPart *p)
{
    p->position.y -= 60;
    if (p->position.y < p->target.y) {
        p->position.y = p->target.y;
        p->velocityY = 30;
        p->bodyCollider.flags |= 4;
        p->attackFlags |= 4;
        p->spriteFlags |= 512;
        p->timer = 0;
        p->update = Armor_UpdatePartRebound;
        ScaledShadow_Destroy(p->shadow);
        Sound_PlaySongChecked(484);
    }
}
