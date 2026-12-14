#include "scene/actor/actor_attachment_state.h"
static inline u8 IsRemoving(struct ActorAttachmentSlotView *slot)
{
    u32 bit = 1;
    if (slot->status[0] & bit)
        return TRUE;
    return FALSE;
}
u8 ActorAttachment_TickRemoval(struct ActorAttachmentManagerView *manager,
                                struct ActorAttachmentSlotView *slot)
{
    struct ContactSwarmSprite *sprite = &slot->sprite;

    if (slot->timer <= 0) {
        if (IsRemoving(slot)) {
            s32 i;
            s32 id;

            for (i = 0; i < 3; i++) {
                slot->status[i] = 0;
                slot->phase[i] = 0;
                slot->counters[i] = 0;
                slot->thresholds[i] = 0;
            }
            slot->update = NULL;
            slot->value = NULL;
            slot->followMode = 0;
            sprite->flags |= 1;
            id = slot->slotId;
            manager->occupiedMask &= ~(1 << id);
            Sprite_Remove(sprite);
            slot->spriteLinked = 0;
            slot->slotId = -1;
            return 1;
        }
    } else {
        if (slot->timer > 10 && IsRemoving(slot)) {
            gRandomIndex = (gRandomIndex + 1) & 1023;
            sprite->position.x += Mod(((u16 *)RANDOM_TABLE_ADDR)[gRandomIndex], 20) - 10;
        }
        ActorAttachment_NotifySourceState(slot);
        slot->timer--;
    }
    return 0;
}
