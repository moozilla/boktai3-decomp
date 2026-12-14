#include "npc/story_character/scene_character.h"
/* Per-frame actor tick: clear the display flags, advance the frame counter,
 * install a requested motion (query), then run the motion with the old count. */
s32 Actor_TickCallbacks(void *context, struct SceneActor *actor)
{
    u32 frame;
    void (*motion)(void *, struct SceneActor *, u32);
    actor->flags = 0;
    actor->finished = 0;
    frame = actor->stateFrame++;
    actor->query(actor);
    motion = actor->motionCallback;
    if (motion)
        motion(context, actor, frame);
    return 0;
}
