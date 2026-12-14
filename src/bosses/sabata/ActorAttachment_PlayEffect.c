#include "bosses/sabata/sabata.h"

void *ActorAttachment_UpdateFromDescriptor(void *, void *, int, int, void *, int, int, int);
void Sound_PlaySong(u32);
/* Show emote EFFECT over Sabata (the attachment descriptor is his body), with its sound. The
 * same three emotes and sounds as Otenko_PlayAttachmentEffect and CoffinBike_DispatchCommands. */
void ActorAttachment_PlayEffect(struct Sabata *actor, s32 effect)
{
    switch (effect) {
        case 1:
            actor->emote = ActorAttachment_UpdateFromDescriptor(
                actor->emote, &actor->base.body, actor->emoteSet, 1, 0, 0, 0, 0x50);
            Sound_PlaySong(0x1B1);
            break;
        case 3:
            actor->emote = ActorAttachment_UpdateFromDescriptor(
                actor->emote, &actor->base.body, actor->emoteSet, 3, 0, 0, 0, 0x50);
            Sound_PlaySong(0x1EC);
            break;
        case 2:
            actor->emote = ActorAttachment_UpdateFromDescriptor(
                actor->emote, &actor->base.body, actor->emoteSet, 2, 0, 0, 0, 0x50);
            Sound_PlaySong(0x1ED);
            break;
    }
}
