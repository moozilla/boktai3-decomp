#include "scene/actor/actor_attachment_manager.h"
struct ActorAttachmentSlotView *
ActorAttachment_CreatePartsSlotWithCount(u8 frame, struct ContactPosition *anchor, void *ownerId,
                                         s32 z, u32 action, s16 *value, s32 count, s32 partCount,
                                         struct ActorAttachmentFollowView *follow, void *source)
{
    return ActorAttachment_CreateMeterPartsSlot(frame, anchor, ownerId, z, action, value, count,
                                                partCount, follow, source);
}
