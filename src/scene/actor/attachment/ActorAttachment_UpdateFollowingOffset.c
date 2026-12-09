#include "scene/actor/actor_attachment_manager.h"
void ActorAttachment_TickDescendingSprite(struct ActorAttachmentSlotView *);
void ActorAttachment_TickValueFrame(struct ActorAttachmentSlotView *);
void ActorAttachment_TickRisingPart(struct ActorAttachmentSlotView *);
void ActorAttachment_TickDetachedParts(struct ActorAttachmentSlotView *);
void ActorAttachment_TickLandingBounce(struct ActorAttachmentSlotView *);
void ActorAttachment_TickAscendingSprite(struct ActorAttachmentSlotView *);
static void (*sActorAttachmentFollowHandlers[])(struct ActorAttachmentSlotView *) = {
    ActorAttachment_TickDescendingSprite, ActorAttachment_TickValueFrame,
    ActorAttachment_TickRisingPart,       ActorAttachment_TickDetachedParts,
    ActorAttachment_TickLandingBounce,    ActorAttachment_TickLandingBounce,
    ActorAttachment_TickAscendingSprite,
};
void Effect_SetOrigin(struct ActorAttachmentPartSprite *, s32, s32);
void ActorAttachment_UpdateFollowingOffset(struct ActorAttachmentSlotView *slot)
{
    struct ActorAttachmentFollowView *follow = slot->followActor;

    if (follow) {
        s32 x, z;

        if (slot->action == 0xFF) {
            slot->offset = follow->offset;
        } else {
            ActorAttachment_GetActionOffset(slot->resourceKind, slot->action, follow->direction, &x,
                                            &z, slot->source);
            if (slot->resourceKind == 2 || slot->resourceKind == 3) {
                s32 i;

                for (i = 0; i <= 2; i++) {
                    if ((slot->partMask >> i) & 1)
                        Effect_SetOrigin(&slot->parts[i], x, z);
                }
            } else {
                slot->offset.x = x;
                slot->offset.y = 0;
                slot->offset.z = z;
            }
        }
    }
    Callback_InvokeActor(slot, sActorAttachmentFollowHandlers[slot->resourceKind]);
}
