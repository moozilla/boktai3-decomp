#include "global.h"

void Actor_UpdateTargetFacing(void *, void *);

void SceneCharacter_FaceSceneTarget(void *context, void *character)
{
    Actor_UpdateTargetFacing(context, character);
}
