#include "scene/actor/actor_attachment_manager.h"
void Effect_Remove(void *);
struct ActorAttachmentSlotView *
ActorAttachment_ReleasePartsResource(struct ActorAttachmentSlotView *slot, u32 resourceKind,
                                     void *ownerId)
{
    struct ActorAttachmentManagerView *manager;
    struct ActorAttachmentPartSprite *parts;
    if (!slot)
        return NULL;
    manager = gActorAttachmentManager;
    if (!manager)
        return NULL;
    parts = slot->parts;
    if (slot->slotId < 0 || slot->ownerId != ownerId)
        return NULL;
    if (slot->resourceKind == resourceKind) {
        s32 id = slot->slotId;
        s32 i;

        manager->occupiedMask &= ~(1 << id);
        for (i = 0; i <= 2; i++) {
            if ((slot->partMask >> i) & 1)
                Effect_Remove(&parts[i]);
        }
        slot->partMask = 0;
        Memory_Clear(slot, 0x138);
        slot->slotId = 0xFF;
        return NULL;
    }
    return slot;
}
