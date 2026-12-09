#include "global.h"
struct ActionGroupEntry {
    u8 unknown0[0x9a];
    u8 kind;
    u8 unknown9B[9];
};
struct ActionGroup {
    u8 unknown0[0x38];
    u32 selected;
    struct ActionGroupEntry entries[4];
};
void SceneColliderEffect_ResetState(void);
struct SceneColliderEffect;
struct SceneColliderEffectPool;
void SceneColliderEffect_UpdateFallingSprite(struct SceneColliderEffectPool *,
                                             struct SceneColliderEffect *);
void SceneColliderEffect_UpdateCollider(u32, struct SceneColliderEffect *);
static void *sActionGroupCallbacks[] = {
    SceneColliderEffect_ResetState,
    SceneColliderEffect_UpdateFallingSprite,
    SceneColliderEffect_UpdateCollider,
};
s32 sub_08249240(void *, void *, void *);
static inline u8 ActionGroup_IsSelected(struct ActionGroup *group, s32 index)
{
    if (group->selected & (1 << index))
        return TRUE;
    return FALSE;
}
s32 ActionGroup_RunSelectedCallbacks(struct ActionGroup *group)
{
    struct ActionGroupEntry *entries = group->entries;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (ActionGroup_IsSelected(group, i)) {
            struct ActionGroupEntry *entry =
                (struct ActionGroupEntry *)(i * sizeof(*entries) + (u32)entries);
            sub_08249240(group, entry, sActionGroupCallbacks[entry->kind]);
        }
    }
    return 0;
}
