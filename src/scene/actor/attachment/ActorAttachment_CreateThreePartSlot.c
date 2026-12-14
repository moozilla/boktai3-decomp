#include "scene/actor/actor_attachment_manager.h"
struct ActorAttachmentSlotView *
ActorAttachment_CreateThreePartSlot(u8 frame, struct ContactPosition *anchor, void *ownerId, s32 z,
                                    u32 action, s16 *value, s32 count,
                                    struct ActorAttachmentFollowView *follow, void *source)
{
    return ActorAttachment_CreateMeterPartsSlot(frame, anchor, ownerId, z, action, value, count, 3,
                                                follow, source);
}
