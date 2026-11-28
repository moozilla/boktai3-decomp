#include "global.h"
#include "engine/engine.h"
#include "objects/sun_orb/sun_orb_effect.h"

void Sound_StopSong(u32);
void SceneDistance_ClearLinkedEntry(s32);
void OrbitEffect_RemoveTrailSprites(struct OrbitEffect *);

void OrbitEffect_RemoveSlot(struct OrbitEffectManager *manager, struct OrbitEffect *effect,
                            s32 index)
{
    struct ContactCollider *collider;

    manager->unk_EEC--;
    Sound_StopSong(0x564);
    SceneDistance_ClearLinkedEntry(index);
    OrbitEffect_RemoveTrailSprites(effect);
    effect->params.kind = 0;
    collider = &effect->collider;
    collider->flags |= 4;
    effect->secondarySprite.flags = (effect->secondarySprite.flags & ~2) | 1;
    Sprite_Remove(&effect->secondarySprite);
    effect->sprite.flags = (effect->sprite.flags & ~2) | 1;
    Sprite_Remove(&effect->sprite);
    manager->activeSlots &= ~(1 << index);
}
