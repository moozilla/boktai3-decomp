#include "scene/actor/actor_attachment_manager.h"
void ActorAttachment_NoOp(void);
void ActorAttachment_UpdateFollowingOffset(struct ActorAttachmentSlotView *);
static void *sActorAttachmentModeHandlers[] = {
    ActorAttachment_NoOp,
    ActorAttachment_UpdateFollowingOffset,
    NULL,
};
s32 ActorAttachment_TickManager(struct ActorAttachmentManagerView *manager)
{
    struct ActorAttachmentSlotView *slots = manager->slots;

    if (manager->occupiedMask) {
        s32 i;

        for (i = 0; i < 8; i++)
            Callback_InvokeActor(&slots[i], sActorAttachmentModeHandlers[slots[i].followMode]);
    }
    return 0;
}
