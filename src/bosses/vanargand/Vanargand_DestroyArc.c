#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void Sprite_Remove(void *);

void Vanargand_DestroyArc(struct PositionedArc *arc)
{
    struct DisplaySequenceSprite *node = arc->nodes;
    s32 i;
    for (i = 5; i >= 0; i--) {
        if (node->active != 0)
            Sprite_Remove(node);
        node++;
    }
}
