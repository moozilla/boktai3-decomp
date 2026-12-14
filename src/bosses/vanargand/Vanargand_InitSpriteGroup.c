#include "bosses/vanargand/vanargand_pair_attack.h"

enum { VANARGAND_GROUP_PALETTE_KEY = 0x6F };

s32 AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);

void Vanargand_InitSpriteGroup(struct VanargandPairAttack *owner, struct PositionedArc *arc,
                               struct ContactPosition *start, struct ContactPosition *end)
{
    struct SpriteRenderResource *animation;
    struct DisplaySequenceSprite *node;
    s32 i;

    arc->start = start;
    arc->end = end;
    animation = &arc->animation;
    AnimData_Load(animation, 0x89CB);
    animation->paletteKey = VANARGAND_GROUP_PALETTE_KEY;
    animation->palette = owner->palettes[0];
    node = arc->nodes;
    for (i = 0; i <= 5; i++) {
        Sprite_Init(node, &arc->animation, 0);
        node->frame = i + 0x18;
        ZeroFill8(&node->position);
        node->flags |= 1;
        node->priority = 2;
        node++;
    }
}
