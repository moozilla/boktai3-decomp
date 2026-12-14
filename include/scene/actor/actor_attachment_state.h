#ifndef GUARD_ACTOR_ATTACHMENT_STATE_H
#define GUARD_ACTOR_ATTACHMENT_STATE_H
#include "scene/actor/actor_attachment.h"
#include "scene/collision/contact_swarm.h"
#include "engine/ram.h"
struct ActorAttachmentPartResource {
    u32 unknown0;
    u16 tileBase;
};
struct ActorAttachmentPartSprite {
    u32 flags;
    u8 unknown4[4];
    u16 tile;
    u8 width, height;
    u8 unknownC[0xC];
    struct ContactPosition position;
    u8 unknown20[8];
};
struct ActorAttachmentFollowView {
    void *identity;
    u32 flags;
    u8 unknown8;
    u8 direction;
    u8 unknownA[2];
    struct ContactPosition anchor;
    u8 unknown14[0x34 - 0x14];
    struct ContactPosition offset;
};
struct ActorAttachmentSlotView {
    struct ContactPosition *anchor;
    struct ContactPosition jitter[3];
    struct ContactPosition offset;
    /* the owner's body id (the follow actor's identity), the key ActorAttachment_ReleaseResource
     * matches; measured: the White Forest hounds' names 0x331D/0x331E */
    void *ownerId;
    /* World heights (y up) relative to the anchor's y (ActorAttachment_TickRisingSprite /
     * _TickSinkingSprite / _TickLandingBounce). A rising sprite is drawn at anchor y + start +
     * heightDrift (drift += 25 or 10 a frame) until it stops at anchor y + rest; a sinking one
     * starts from anchor y + start + rest and drifts down (-4 or -3) to rest - 16. current is the
     * drawn height. Measured: a White Forest hound's alert mark (rest 390, start 310) pops up
     * from 591 to 646 over three frames and stays there. */
    struct {
        s16 unused, rest, start, current;
    } height;
    u8 frame;
    /* 1 while the slot is in use (set by the creators, cleared with its occupiedMask bit when
     * the slot is released); also indexes the per-frame handler: 1 runs
     * ActorAttachment_UpdateFollowingOffset, 0 nothing (ActorAttachment_TickManager) */
    u8 inUse;
    u8 flags, action;
    u16 heightDrift; /* signed: accumulated climb (+) or drop (-) since the sprite appeared */
    u8 status[3], phase[3];
    u8 partMask;
    s8 slotId;
    u8 kind, resourceKind;
    s16 timer, thresholds[3];
    u8 spriteLinked; /* sprite is in the display list (Sprite_Remove on release) */
    u8 unknown49[3];
    s16 *value;
    s32 counters[3];
    void *source;
    struct ContactSwarmSprite sprite;
    struct ActorAttachmentPartSprite parts[3];
    struct DisplaySequenceState sequences[3];
    struct ActorAttachmentFollowView *followActor;
};
struct ActorAttachmentManagerView {
    u8 task[0x18];
    u8 graphicsA[0x1C], graphicsB[0x1C];
    void *sequenceA, *sequenceB;
    const struct ActorAttachmentPartResource *partResource;
    struct ActorAttachmentSlotView slots[8];
    u32 occupiedMask;
};
static inline u32 ActorAttachment_ReadByteFlags(u32 mask, const u8 *flags)
{
    return *flags & mask;
}
static inline u8 ActorAttachment_TestByteFlags(u32 mask, const u8 *flags)
{
    if (ActorAttachment_ReadByteFlags(mask, flags))
        return TRUE;
    return FALSE;
}
void ActorAttachment_BeginPartJitter(struct ActorAttachmentSlotView *, s32);
void ActorAttachment_NotifySourceState(struct ActorAttachmentSlotView *);
#endif
