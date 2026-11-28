#include "global.h"
#include "monsters/sword/sword_task.h"

void Sprite_Remove(void *);
void Collider_Remove(void *);
void ScaledShadow_Destroy(void *);
void SceneLink_RemoveNode(void *);
s32 Sword_DestroyTask(struct SwordTask *sword)
{
    s32 i;

    Sprite_Remove(&sword->sprite);
    ScaledShadow_Destroy(sword->shadow);
    SceneLink_RemoveNode(&sword->status);
    Collider_Remove(&sword->attack);
    Collider_Remove(&sword->body);
    for (i = 0; i < 4; i++)
        Sprite_Remove(&sword->segments[i]);
    for (i = 0; i < sword->count; i++) {
        struct SwordComponent *component = &sword->components[i];

        Sprite_Remove(component);
        Collider_Remove(&component->attack);
        Collider_Remove(&component->body);
    }
    return 0;
}
