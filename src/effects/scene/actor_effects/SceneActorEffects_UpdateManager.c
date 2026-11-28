#include "global.h"
#include "effects/scene/active_list_layout.h"
#include "effects/scene/effect_group_layout.h"
void sub_08249240(void *, void *, u32);
u32 SceneActorEffects_UpdateManager(struct ActiveList *manager)
{
    u8 *group = manager->head;
    while (group) {
        sub_08249240(manager, group, *(u32 *)(group + 0x12c));
        group = *(u8 **)(group + 0x134);
    }
    return 0;
}
