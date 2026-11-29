#include "scene/actor/actor_attachment_manager.h"
void ActorAttachment_LoadManagerResources(struct ActorAttachmentManagerView *);
s32 ActorAttachment_InitManager(struct ActorAttachmentManagerView *manager)
{
    manager->occupiedMask = 0;
    ActorAttachment_LoadManagerResources(manager);
    gActorAttachmentManager = manager;
    return 0;
}
