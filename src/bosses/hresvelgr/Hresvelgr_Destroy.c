#include "global.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void SceneActors_Destroy(void *);
void Anim_Remove(void *);
void ScaledShadow_Destroy(void *);
void Collider_Remove(void *);

s32 Hresvelgr_Destroy(struct HresvelgrTravelActor *actor)
{
    s32 i;
    SceneActors_Destroy(actor);
    Anim_Remove(&actor->animation);
    ScaledShadow_Destroy(actor->scaledShadow);
    for (i = 0; i < 2; i++)
        Collider_Remove(&actor->bodyColliders[i]);
    gHresvelgr = 0;
    return 0;
}
