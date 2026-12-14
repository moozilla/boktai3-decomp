#include "global.h"
#include "bosses/count/count.h"

void ScaledShadow_Destroy(void *);
void Collider_Remove(void *);
void Anim_Remove(void *);
void SceneActors_Destroy(void *);

int Count_Destroy(struct Count *count)
{
    ScaledShadow_Destroy(&count->shadow);
    Collider_Remove(&count->hitCollider);
    Anim_Remove(&count->animation);
    SceneActors_Destroy(count);
    return 0;
}
