#include "global.h"
#include "engine/ram.h"
#include "effects/scene/effect_group_entry_layout.h"
struct EffectGroup {
    u8 unknown0[0xc];
    struct EffectGroupEntry entries[4];
};
void Effect_Remove(void *);
void EffectGroup_Unlink(void *, void *);
u32 SceneActorEffects_DestroyGroup(struct EffectGroup *group)
{
    s32 i;
    for (i = 0; i < 4; i++)
        Effect_Remove(&group->entries[i].flags);
    if (gSceneActorEffectsManager)
        EffectGroup_Unlink(gSceneActorEffectsManager, group);
    return 0;
}
