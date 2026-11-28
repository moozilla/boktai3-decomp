#include "bosses/vanargand/scene_departure_display.h"

void VanargandHead_OnTargetContact(void);
void TargetRegistry_RegisterSceneActor(void *, void *, void (*)(void));

void VanargandHead_RegisterRenderCallback(struct DepartureActor *actor)
{
    TargetRegistry_RegisterSceneActor(actor->targetEntry, &actor->damageSource,
                                      VanargandHead_OnTargetContact);
}
