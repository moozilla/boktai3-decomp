#include "npc/story_character/scene_character.h"

u32 SceneMessages_UnregisterReceiver(void *);

u32 StoryCharacter_OnUnregisterReceiver(u32 a, struct SceneNpc *actor)
{
    return SceneMessages_UnregisterReceiver(&actor->receiver);
}
