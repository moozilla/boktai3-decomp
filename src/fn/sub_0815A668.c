#include "global.h"
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void Player_AddExperience(s32);
void Player_AddExpFromScript(void)
{
    if (Script_SeekToKeyword(0x65))
        Player_AddExperience(Script_GetValue());
}
