#include "effects/scene/repeated_effect.h"
void SceneBody_Unregister(void *);
void Sprite_Remove(void *);
void Collider_Remove(void *);
s32 RepeatedEffect_DestroyManager(struct RepeatedEffectManager *manager)
{
    s32 i;
    for (i = 0; i < manager->count; i++) {
        if (manager->entries[i].bodyRegistered)
            SceneBody_Unregister(manager->entries[i].body);
        Sprite_Remove(&manager->entries[i].sprite);
        Collider_Remove(&manager->entries[i].collider);
    }
    gRepeatedEffectManager = 0;
    return 0;
}
