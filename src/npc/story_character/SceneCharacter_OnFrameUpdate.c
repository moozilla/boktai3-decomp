#include "npc/story_character/scene_character.h"
s32 Actor_UpdateMovementAnimationAndEffects(void *, struct SceneActor *);
void SceneCharacter_DispatchCutsceneCommands(struct SceneActor *);
s32 SceneCharacter_OnFrameUpdate(void *context, struct SceneActor *p)
{
    Actor_UpdateMovementAnimationAndEffects(context, p);
    SceneCharacter_DispatchCutsceneCommands(p);
    return p->requestedMotion = 0;
}
