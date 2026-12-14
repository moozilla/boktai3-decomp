#include "scene/actor/actor_attachment_manager.h"
#include "system/game_state/game_state_flags.h"
static inline void *ActorAttachment_GetSpriteGraphics(struct ActorAttachmentManagerView *manager,
                                                      s32 kind)
{
    switch (kind) {
        case 0:
            return manager->graphicsA;
        case 1:
        case 4:
        case 5:
            return manager->graphicsB;
        default:
            return NULL;
    }
}
struct ActorAttachmentSlotView *
ActorAttachment_CreateSpriteSlot(u8 frame, struct ContactPosition *anchor, void *update, s32 y,
                                 s32 z, u32 action, void *source,
                                 struct ActorAttachmentFollowView *follow)
{
    struct ActorAttachmentManagerView *existing;
    struct ActorAttachmentManagerView *manager;
    struct ActorAttachmentSlotView *slot;
    struct ContactSwarmSprite *sprite;
    void *graphics;
    void *sequence;
    s32 xOffset, zOffset;
    existing = gActorAttachmentManager;
    if (!existing) {
        manager = ActorAttachment_CreateManager();
        if (!manager)
            return NULL;
    } else
        manager = existing;
    if (!follow)
        return NULL;
    slot = ActorAttachment_AllocateSlotHeader(manager);
    if (!slot)
        return NULL;
    slot->followActor = follow;
    slot->frame = frame;
    slot->followMode = 1;
    slot->kind = 0;
    slot->action = action;
    slot->heightDrift = 0;
    slot->update = update;
    slot->height.rest = y;
    slot->height.start = z;
    slot->status[0] = 1;
    slot->timer = 10;
    // concession-ok(literal-param): the shared world flag predicate, asked about one feature bit
    if (GameState_TestWorldFlags(0x80))
        slot->resourceKind = 6;
    else
        slot->resourceKind = 0;
    slot->spriteLinked = 1;
    slot->anchor = anchor;
    slot->source = source;
    zOffset = 0;
    xOffset = 0;
    sprite = &slot->sprite;
    graphics = ActorAttachment_GetSpriteGraphics(manager, slot->kind);
    Sprite_Init(sprite, graphics, 0);
    if (slot->action == 255) {
        slot->offset = slot->followActor->offset;
    } else {
        ActorAttachment_GetActionOffset(slot->resourceKind, slot->action,
                                        slot->followActor->direction, &xOffset, &zOffset,
                                        slot->source);
        slot->offset.x = xOffset;
        slot->offset.y = 0;
        slot->offset.z = zOffset;
    }
    sprite->flags |= 1;
    // concession-ok(literal-param): the shared world flag predicate, asked about one feature bit
    if (GameState_TestWorldFlags(0x80))
        sprite->flags |= 0x10;
    sprite->priority = 1;
    slot->sequences[0].sequenceId = 255;
    switch (slot->kind) {
        case 0:
            sequence = manager->sequenceA;
            break;
        case 2:
        case 3:
            sequence = manager->sequenceB;
            break;
        case 1:
        case 4:
        case 5:
        default:
            sequence = NULL;
            break;
    }
    Anim_SetSequence(&slot->sequences[0], sequence, slot->frame, 0, 0);
    sprite = &slot->sprite;
    sprite->position = *anchor;
    slot->spriteLinked = 1;
    return slot;
}
