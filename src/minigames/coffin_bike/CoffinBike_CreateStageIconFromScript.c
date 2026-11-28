#include "engine/engine.h"
#include "link/wireless/scene_pool.h"
#include "global.h"
void StageIconDisplay_Create(u32, u32, void (*)(void), void *);
void CoffinBike_StopWithMessage(void);
void CoffinBike_CreateStageIconFromScript(void)
{
    s32 i = Script_GetKeywordValue('i', 0);
    if (gParticipantActors[i])
        StageIconDisplay_Create(0, 0, CoffinBike_StopWithMessage, gParticipantActors[i]);
}
