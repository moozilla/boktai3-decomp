#include "npc/story_character/scene_character.h"

void StoryCharacter_ProcessDirectionMessages(struct SceneActor *);
void Actor_UpdateMovementAnimationAndEffects(u32, struct SceneActor *);

s32 StoryCharacter_OnUpdateDisplay(u32 context, struct SceneActor *character)
{
    StoryCharacter_ProcessDirectionMessages(character);
    Actor_UpdateMovementAnimationAndEffects(context, character);
    character->requestedMotion = 0;
    return 0;
}
