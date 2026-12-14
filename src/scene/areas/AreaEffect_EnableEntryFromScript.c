#include "global.h"
#include "scene/areas/area_effect.h"
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void AreaEffect_EnableEntryFromScript(void)
{
    struct AreaEffectManager *manager = gAreaEffectManager;
    if (manager && Script_SeekToKeyword('n')) {
        u32 tag = Script_GetValue();
        s32 i;
        for (i = 0; i < manager->count; i++) {
            if (manager->entries[i].tag && manager->entries[i].tag == tag) {
                manager->entries[i].enabled = 1;
                if (manager->entries[i].hasSprite && manager->visible)
                    manager->entries[i].sprite.flags &= ~1;
                break;
            }
        }
    }
}
