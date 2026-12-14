#include "scene/actor/actor_attachment_manager.h"
#include "system/game_state/game_state_flags.h"
#include "engine/math/monster_particle_random.h"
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
static inline void ActorAttachment_SetupSprite(struct ActorAttachmentManagerView *manager,
                                               struct ActorAttachmentSlotView *slot,
                                               struct ContactPosition *anchor)
{
    struct ContactSwarmSprite *sprite;
    void *graphics;
    void *sequence;
    s32 xOffset, zOffset;
    zOffset = 0;
    xOffset = 0;
    sprite = &slot->sprite;
    graphics = ActorAttachment_GetSpriteGraphics(manager, slot->kind);
    Sprite_Init(sprite, graphics, 0);
    if (slot->action == 255) {
        slot->offset = slot->followActor->offset;
        sprite->flags |= 1;
    } else {
        ActorAttachment_GetActionOffset(slot->resourceKind, slot->action,
                                        slot->followActor->direction, &xOffset, &zOffset,
                                        slot->source);
        slot->offset.x = xOffset;
        slot->offset.y = 0;
        slot->offset.z = zOffset;
        sprite->flags |= 1;
    }
    // concession-ok(literal-param): the shared world flag predicate, asked about one feature bit
    if (GameState_TestWorldFlags(0x80)) {
        sprite->flags |= 0x10;
        sprite->priority = 1;
    } else {
        sprite->priority = 1;
    }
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
}
struct ActorAttachmentSlotView *
ActorAttachment_CreateValueSpriteSlot(u8 frame, struct ContactPosition *anchor, void *update, s32 y,
                                      s32 z, u32 action, s16 *value, s16 count, u32 emitBurst,
                                      void *source, struct ActorAttachmentFollowView *follow)
{
    struct ActorAttachmentManagerView *existing;
    struct ActorAttachmentManagerView *manager;
    struct ActorAttachmentSlotView *slot;
    struct ContactPosition burstPositions[3];
    s32 i;
    s32 found;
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
    slot->frame = frame;
    slot->followMode = 1;
    slot->height.rest = y;
    slot->action = action;
    slot->height.start = z;
    slot->height.current = z;
    slot->thresholds[0] = Div(count, 5);
    slot->spriteLinked = 1;
    slot->followActor = follow;
    slot->value = value;
    found = FALSE;
    for (i = 4; i > 0; i--) {
        if (*slot->value >= slot->thresholds[0] * i) {
            slot->frame = 4 - i;
            found = TRUE;
            break;
        }
    }
    if (!found)
        slot->frame = 3;
    slot->update = update;
    slot->resourceKind = 1;
    slot->kind = 1;
    slot->anchor = anchor;
    slot->source = source;
    ActorAttachment_SetupSprite(manager, slot, anchor);
    slot->spriteLinked = 1;
    if (!(gEngineFlags & 0x100) && emitBurst == 1) {
        Mod(ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR), 3);
        for (i = 0; i < 3; i++) {
            burstPositions[i].x = slot->anchor->x;
            burstPositions[i].y = slot->anchor->y + z;
            burstPositions[i].z = slot->anchor->z;
        }
    }
    return slot;
}
