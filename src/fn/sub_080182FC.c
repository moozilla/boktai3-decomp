#include "global.h"
extern u8 *gUnk_02000090;
u8 *Task_Create(u32, u32);
void Task_SetCallbacks(u8 *, void (*)(void), void (*)(void));
s32 Weather_Initialize(u8 *);
void Task_Kill(u8 *);
void Weather_Update(void);
void Weather_Destroy(void);
u8 *Weather_Create(void)
{
    u8 *r;
    if (gUnk_02000090 != 0)
        return gUnk_02000090;
    r = Task_Create(9, 0x8ec);
    if (r) {
        Task_SetCallbacks(r, Weather_Update, Weather_Destroy);
        if (Weather_Initialize(r) < 0) {
            Task_Kill(r);
            return 0;
        }
    }
    return r;
}
