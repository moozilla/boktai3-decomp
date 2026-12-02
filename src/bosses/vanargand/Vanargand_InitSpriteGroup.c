#include "bosses/vanargand/vanargand_pair_attack.h"

enum { VANARGAND_GROUP_PALETTE_KEY = 0x6F };

struct VanargandGroupSprite {
    u32 flags;
    u8 unknown4[3];
    u8 mode;
    u8 unknown8[8];
    u16 order;
    u8 unknown12[10];
    s16 position[4];
    u8 unknown24[8];
};

struct VanargandSpriteGroup {
    struct VanargandGroupSprite sprites[6];
    struct SpriteRenderResource animation;
    void *field124;
    void *field128;
};

s32 AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);

void Vanargand_InitSpriteGroup(struct VanargandPairAttack *owner, struct VanargandSpriteGroup *group, void *arg2,
                               void *arg3)
{
    struct SpriteRenderResource *animation;
    struct VanargandGroupSprite *sprite;
    s32 i;

    group->field124 = arg2;
    group->field128 = arg3;
    animation = &group->animation;
    AnimData_Load(animation, 0x89CB);
    animation->paletteKey = VANARGAND_GROUP_PALETTE_KEY;
    animation->palette = owner->palettes[0];
    sprite = group->sprites;
    for (i = 0; i <= 5; i++) {
        Sprite_Init(sprite, &group->animation, 0);
        sprite->order = i + 0x18;
        ZeroFill8(sprite->position);
        sprite->flags |= 1;
        sprite->mode = 2;
        sprite++;
    }
}
