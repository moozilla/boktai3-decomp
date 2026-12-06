#include "global.h"
#include "player/player.h"
// Script command for a player index that reads and discards an optional T value; no effect
s32 Script_GetOptionalIValue(void);
bool32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);

void LinkPlayer_ScriptIgnoreTKeyword(void)
{
    s32 i = Script_GetOptionalIValue();
    if (gPlayers[i] != NULL) {
        if (Script_SeekToKeyword('T'))
            Script_GetValue();
    }
}
