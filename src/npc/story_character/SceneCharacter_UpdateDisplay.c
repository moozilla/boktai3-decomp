#include "npc/story_character/scene_character.h"

void Actor_UpdateVisibilityAndShadow(void *, struct SceneActor *);
void SceneCharacter_UpdatePaletteFade(void *, struct SceneActor *);
void SceneCharacter_UpdateFloatBob(void *, struct SceneActor *);

s32 SceneCharacter_UpdateDisplay(void *context, struct SceneActor *actor)
{
    Actor_UpdateVisibilityAndShadow(context, actor);
    if (actor->kind == 29 || actor->kind == 9) {
        SceneCharacter_UpdatePaletteFade(context, actor);
        SceneCharacter_UpdateFloatBob(context, actor);
    }
    return 0;
}
