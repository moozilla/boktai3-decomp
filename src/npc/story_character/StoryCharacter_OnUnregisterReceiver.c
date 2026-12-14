#include "npc/story_character/scene_character.h"

u32 SceneMessages_UnregisterReceiver(void *);

u32 StoryCharacter_OnUnregisterReceiver(void *context, struct SceneActor *actor)
{
    return SceneMessages_UnregisterReceiver(&actor->receiver.queue);
}
