#include "scene/collision/scene_actor_contacts.h"

s32 SceneActorContacts_ResetList(void); /* void; its r0 is returned */

/* Makes the manager the owner of the contact list (gSceneActorContactManager), resets the list
   and stores the resource id; returns the reset's r0. */
s32 SceneActorContacts_SetOwner(struct SceneActorContactManager *manager, u16 resourceId)
{
    s32 result;
    gSceneActorContactManager = manager;
    result = SceneActorContacts_ResetList();
    manager->resourceId = resourceId;
    return result;
}
