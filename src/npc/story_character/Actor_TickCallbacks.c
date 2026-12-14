#include "npc/story_character/scene_character.h"
typedef void (*ActorStateCallback)(void *, struct SceneActor *, u32);
/* Per-frame actor tick: clear the display flags, advance the frame counter,
 * run the update hook, then the current state's callback with the old count. */
s32 Actor_TickCallbacks(void *context, struct SceneActor *actor)
{
    u32 frame;
    ActorStateCallback cb;
    actor->flags = 0;
    actor->finished = 0;
    frame = actor->stateFrame++;
    actor->query(actor);
    cb = (ActorStateCallback)actor->motionCallback;
    if (cb)
        cb(context, actor, frame);
    return 0;
}
