#include "global.h"
#include "ram.h"
struct G {
    u32 a, b, c, d, e;
};
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void Time_SetDateMenuFromScript(void)
{
    if (Script_SeekToKeyword(0x6f))
        (*(struct G *)gTimeDateMenuParams).c = Script_GetValue();
    if (Script_SeekToKeyword(0x63))
        (*(struct G *)gTimeDateMenuParams).d = Script_GetValue();
    if (Script_SeekToKeyword(0x66))
        (*(struct G *)gTimeDateMenuParams).e = Script_GetValue();
}
