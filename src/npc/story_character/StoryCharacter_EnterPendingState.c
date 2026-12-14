#include "npc/story_character/scene_character.h"
#include "npc/manager/scene_actor_lifecycle.h"

void Actor_OnHiddenIdleUpdate(void *, struct SceneActor *);
void Actor_OnIdleUpdate(void *, struct SceneActor *);
void Actor_UpdateWalkToPosition(void *, struct SceneActor *);
void Actor_UpdateTurnToAngle(void *, struct SceneActor *);
void Actor_OnDescendingFadeUpdate(void *, struct SceneActor *, int);
void Actor_OnRisingFadeUpdate(void *, struct SceneActor *, int);
void Actor_OnConfiguredAnimationUpdate(void *, struct SceneActor *);
void Actor_OnPathFollowUpdate(void *, struct SceneActor *);
void Actor_UpdateTargetFacing(struct SceneActorManager *, struct SceneActor *);
static void (*sStoryCharacterStateEntries[])() = {
    NULL,
    Actor_OnHiddenIdleUpdate,
    Actor_OnIdleUpdate,
    Actor_UpdateWalkToPosition,
    Actor_UpdateTurnToAngle,
    Actor_OnDescendingFadeUpdate,
    Actor_OnRisingFadeUpdate,
    Actor_OnConfiguredAnimationUpdate,
    Actor_OnPathFollowUpdate,
    Actor_UpdateTargetFacing,
    NULL,
    NULL,
    NULL,
    NULL,
};

s32 StoryCharacter_EnterPendingState(struct SceneActor *npc)
{
    s32 result;
    if (npc->requestedMotion >= 1 && npc->requestedMotion <= 14) {
        void (*callback)(void) = sStoryCharacterStateEntries[npc->requestedMotion];
        npc->motion = npc->requestedMotion;
        npc->motionCallback = callback;
        npc->stateFrame = 0;
        npc->animationEntered = 1;
        npc->animationPhase = 0;
        result = 1;
    } else {
        result = 0;
    }
    return result;
}
