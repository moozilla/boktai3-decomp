#include "scene/actor/actor_attachment_state.h"
void ActorAttachment_TickWideShake(void *, struct ActorAttachmentSlotView *);
void ActorAttachment_TickLandingBounce(struct ActorAttachmentSlotView *slot)
{
    struct ActorAttachmentManagerView *manager = gActorAttachmentManager;
    if (manager) {
        struct ContactSwarmSprite *sprite = &slot->sprite;
        sprite->flags &= ~1;
        sprite->frame = slot->frame;
        if (slot->anchor) {
            sprite->position = *slot->anchor;
            if (slot->counters[0] <= 3) {
                slot->heightDrift += 20;
                slot->height.current = slot->heightDrift + (slot->anchor->y + slot->height.start);
                sprite->position.y = slot->height.current;
            } else if (slot->counters[0] <= 9) {
                slot->timer = 1;
                sprite->position.y = slot->heightDrift + (slot->anchor->y + slot->height.start);
                slot->status[0] |= 1;
                ActorAttachment_TickWideShake(manager, slot);
            } else {
                s32 y = slot->anchor->y + slot->height.start + (s16)slot->heightDrift;
                s32 wave = gSineTable[slot->phase[0]];
                sprite->position.y = y + (wave >> 8);
                slot->phase[0] += 4;
            }
            sprite->position.x += slot->offset.x;
            sprite->position.y += slot->offset.y;
            sprite->position.z += slot->offset.z;
            if (slot->counters[0] <= 9)
                slot->counters[0]++;
        }
    }
}
