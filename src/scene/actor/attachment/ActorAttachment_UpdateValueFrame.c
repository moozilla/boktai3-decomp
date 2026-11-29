#include "scene/actor/actor_attachment_state.h"
void ActorAttachment_UpdateValueFrame(struct ActorAttachmentSlotView *slot)
{
    if (!ActorAttachment_TestByteFlags(4, &slot->status[0])) {
        if (*slot->value <= 0) {
            slot->timer = 20;
            slot->status[0] |= 5;
            slot->frame = 4;
        } else {
            s32 level = 4;
            for (; level > 0; level--) {
                if (*slot->value >= slot->thresholds[0] * level) {
                    slot->frame = 4 - level;
                    break;
                }
            }
            slot->timer = 0;
            {
                s32 keep = ~5;
                slot->status[0] &= keep;
            }
            slot->flags &= ~1;
        }
    }
}
