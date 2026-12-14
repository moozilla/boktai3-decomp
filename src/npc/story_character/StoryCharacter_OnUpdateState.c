#include "npc/story_character/scene_character.h"

u32 StoryCharacter_OnUpdateState(void *context, struct SceneActor *npc)
{
    u32 frame;
    void (*motion)(void *, struct SceneActor *, u32);
    npc->flags = 0;
    npc->finished = 0;
    frame = npc->stateFrame++;
    motion = npc->motionCallback;
    if (motion)
        motion(context, npc, frame);
    return 0;
}
