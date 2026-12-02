#include "global.h"
u8 *Save_GetContinuationData(void);
s32 Save_GetContinuationSize(void);
void GameState_BackupRegionRange(u8 *, s32);
void Save_SnapshotContinuation(void)
{
    GameState_BackupRegionRange(Save_GetContinuationData(), Save_GetContinuationSize());
}
