#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Anim_Remove(void *);
void Sprite_Remove(void *);

void Vanargand_DestroyHeadSprite(struct VanargandHeadSprite *head)
{
    Anim_Remove(&head->animation);
    if (head->chargeSprite.sprite.active != 0)
        Sprite_Remove(&head->chargeSprite);
}
