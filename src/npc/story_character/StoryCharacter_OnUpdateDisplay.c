#include "npc/story_character/scene_character.h"

void StoryCharacter_ProcessDirectionMessages(struct SceneActor *);
void Actor_UpdateMovementAnimationAndEffects(u32, struct SceneActor *);

s32 StoryCharacter_OnUpdateDisplay(u32 a, struct SceneActor *b)
{
    StoryCharacter_ProcessDirectionMessages(b);
    Actor_UpdateMovementAnimationAndEffects(a, b);
    b->requestedMotion = 0;
    return 0;
}
