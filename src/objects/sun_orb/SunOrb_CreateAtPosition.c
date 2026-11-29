#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
#include "objects/dungeon_prop/orbit_motion.h"
#include "engine/ram.h"

void SunOrb_GetOrCreateManager(void);
struct OrbitEffect *SunOrb_FindFreeSlot(struct OrbitEffectManager *, s32 *);
void Sprite_LinkToList(void *, u32);
void OrbitEffect_InitTrailSprites(struct OrbitEffect *);
void Sound_PlaySong(u32);

// confidence=low: claims a free sun orb slot, copies the parameters and starts it at position.
s32 SunOrb_CreateAtPosition(struct OrbitEffectParams *params, struct OrbitEffectPosition *position)
{
    struct OrbitEffectManager *manager = gSlotController;
    s32 slot;
    struct OrbitEffect *effect;
    struct OrbitEffectSprite *sprite, *secondary;

    if (!manager) {
        SunOrb_GetOrCreateManager();
        return -1;
    }
    effect = SunOrb_FindFreeSlot(manager, &slot);
    if (!effect)
        return -1;
    SunOrb_SetUpdateCallback(params, OrbitEffect_UpdateExpansion);
    Memory_Copy(&effect->params, params, sizeof(effect->params));
    effect->frame = 0;
    polar((struct OrbitVector *)&effect->velocity, params->angle, params->speed);
    effect->sprite.position = *position;
    effect->secondarySprite.position = *position;
    effect->sprite.flags = ((effect->sprite.flags | 2) & ~1) | 0x200;
    sprite = &effect->sprite;
    Sprite_LinkToList(sprite, 0);
    effect->secondarySprite.flags = ((effect->secondarySprite.flags | 2) & ~1) | 0x400;
    secondary = &effect->secondarySprite;
    Sprite_LinkToList(secondary, 0);
    sprite->frame = 0;
    secondary->frame = 1;
    if (effect->params.kind == 1) {
        AnimData_SelectPaletteBank(effect->sprite.animation, 0x4F);
        AnimData_SelectPaletteBank(effect->secondarySprite.animation, 0x51);
    } else {
        AnimData_SelectPaletteBank(effect->sprite.animation, 0x51);
        AnimData_SelectPaletteBank(effect->secondarySprite.animation, 0x51);
    }
    effect->sprite.priority = 2;
    effect->secondarySprite.priority = 2;
    OrbitEffect_InitTrailSprites(effect);
    effect->scale = 0;
    effect->unk_3A8 = 0x2000;
    manager->activeSlots |= 1 << slot;
    ContactCollider_ClearFlags(&effect->collider, 4);
    manager->unk_EEC++;
    manager->count++;
    effect->volley.count = 5;
    effect->volley.phase = params->unk_16;
    effect->volley.unk_06 = 0;
    Sound_PlaySong(0x571);
    return slot;
}
