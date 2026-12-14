#include "scene/actor/actor_attachment_state.h"
#include "link/session/room_actor.h"
#include "system/game_state/game_state.h"
void SceneActorPlacement_PlayVariantEventSound(struct RoomActor *, u32);
static inline u8 InCurrentRegion(u16 *regionId)
{
    if (gGameState->region == *regionId)
        return TRUE;
    return FALSE;
}
/* The first time a slot's source actor (a monster in the current region, not fading out)
 * is seen in an event state, play the monster's sound for it; flags bit 0 records that. */
void ActorAttachment_NotifySourceState(struct ActorAttachmentSlotView *slot)
{
    struct RoomActor *source = slot->source;
    if (!source)
        return;
    if (!InCurrentRegion(&source->regionId))
        return;
    if (slot->flags & 1)
        return;
    if (source->controlKind == 0x15)
        return;
    switch (source->category) {
        case MONSTER_CATEGORY_GHOUL:
            Sound_PlaySong(0xEE);
            slot->flags |= 1;
            break;
        case MONSTER_CATEGORY_MUMMY:
            if (slot->resourceKind != 3) {
                Sound_PlaySong(0xFF);
                slot->flags |= 1;
            }
            break;
        case MONSTER_CATEGORY_GOLEM:
            SceneActorPlacement_PlayVariantEventSound(source, 3);
            slot->flags |= 1;
            break;
    }
}
