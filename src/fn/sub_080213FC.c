#include "global.h"
#include "ram.h"

void SceneActors_Unregister(u32 i)
{
    gSceneActorTable[i] = 0;
}
