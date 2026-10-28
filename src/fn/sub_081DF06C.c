#include "global.h"
struct G {
    u32 a, b, c, d, e;
};
extern struct G gTimeDateMenuParams;
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void Time_SetDateMenuFromScript(void)
{
    if (Script_SeekToKeyword(0x6f))
        gTimeDateMenuParams.c = Script_GetValue();
    if (Script_SeekToKeyword(0x63))
        gTimeDateMenuParams.d = Script_GetValue();
    if (Script_SeekToKeyword(0x66))
        gTimeDateMenuParams.e = Script_GetValue();
}
