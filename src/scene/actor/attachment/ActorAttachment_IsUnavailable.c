#include "scene/actor/actor_attachment_manager.h"
s32 ActorAttachment_IsUnavailable(struct ActorAttachmentSlotView *slot)
{
    if (gActorAttachmentManager && slot && slot->inUse)
        return 0;
    return 1;
}
