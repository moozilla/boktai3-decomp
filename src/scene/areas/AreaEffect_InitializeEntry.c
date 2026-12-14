#include "scene/areas/area_effect.h"
void AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);
void AnimData_SelectPaletteBank(void *, u32);
u32 Region_FindContaining(void *);
void AreaEffect_InitializeEntry(struct AreaEffectEntry *entry, s32 kind,
                                struct ContactPosition *position, s32 rotated, u32 graphicsId)
{
    u32 mirror;
    u8 *graphics;
    struct DisplaySequenceSprite *sprite;
    entry->position = *position;
    mirror = rotated ? 4 : 0;
    entry->kind = kind;
    graphics = entry->graphics[0];
    AnimData_Load(graphics, 0xCBE1);
    sprite = &entry->sprite;
    Sprite_Init(sprite, graphics, mirror);
    sprite->frame = entry->kind;
    AnimData_SelectPaletteBank(graphics, graphicsId);
    entry->sprite.position = entry->position;
    entry->sprite.priority = 3;
    entry->hasSprite = 1;
    AreaEffect_SetBounds(entry, kind, position, rotated);
    entry->cachedValue = Region_FindContaining(entry);
}
