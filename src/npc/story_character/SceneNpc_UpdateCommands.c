#include "npc/story_character/scene_character.h"
s32 Actor_UpdateMovementAnimationAndEffects(void *, struct SceneActor *);
void SceneNpc_DispatchCutsceneCommands(struct SceneActor *);
s32 SceneNpc_UpdateCommands(void *context, struct SceneActor *p)
{
    Actor_UpdateMovementAnimationAndEffects(context, p);
    SceneNpc_DispatchCutsceneCommands(p);
    return p->requestedMotion = 0;
}
