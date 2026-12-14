#include "global.h"
#include "monsters/centipede/centipede_body.h"

/* Step lengths for the four frames of the crawl animation. */
static u32 sCentipedeVariantValues[] = {0x1C, 0x1F, 0x26, 0x30};

/* The animation query (animationQuery): the shared route code moves the actor by the value it
 * returns. The centipede moves only on the first tick of each animation frame, by that
 * frame's step length, and sets status bit 0x10000 (meaning unknown) when it does. */
u32 Centipede_OnResolveVariantValue(struct RoomActor *actor)
{
    struct DisplaySequenceState *sequence =
        &((struct SceneActorAnimationSequenceDrawable *)actor->drawable)->sequence;
    if (sequence->elapsed == 0) {
        u32 stepped = 0x10000;
        actor->statusFlags |= stepped;
        return sCentipedeVariantValues[sequence->index & 3];
    }
    return 0;
}
