#include "bosses/sabata/sabata.h"

void *ActorAttachment_UpdateFromDescriptor(void *, void *, int, int, void *, int, int, int);
void Sound_PlaySong(u32);
/* Show emote EFFECT over Sabata (the attachment descriptor is his body), with its sound. The
 * same three emotes and sounds as Otenko_PlayAttachmentEffect and CoffinBike_DispatchCommands. */
void Sabata_ShowEmote(struct Sabata *sabata, s32 effect)
{
    switch (effect) {
        case 1:
            sabata->emote = ActorAttachment_UpdateFromDescriptor(
                sabata->emote, &sabata->base.body, sabata->emoteSet, 1, 0, 0, 0, 0x50);
            Sound_PlaySong(0x1B1);
            break;
        case 3:
            sabata->emote = ActorAttachment_UpdateFromDescriptor(
                sabata->emote, &sabata->base.body, sabata->emoteSet, 3, 0, 0, 0, 0x50);
            Sound_PlaySong(0x1EC);
            break;
        case 2:
            sabata->emote = ActorAttachment_UpdateFromDescriptor(
                sabata->emote, &sabata->base.body, sabata->emoteSet, 2, 0, 0, 0, 0x50);
            Sound_PlaySong(0x1ED);
            break;
    }
}
