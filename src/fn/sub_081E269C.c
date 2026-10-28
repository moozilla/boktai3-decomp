#include "global.h"
struct P {
    u32 a;
    u32 b;
};
extern struct P gSoundTestParams;
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
u32 Script_GetPc(void);
void SoundTest_ConfigureFromScript(void)
{
    if (Script_SeekToKeyword(0x72))
        gSoundTestParams.a = Script_GetPc();
    if (Script_SeekToKeyword(0x63))
        gSoundTestParams.b = Script_GetValue();
}
