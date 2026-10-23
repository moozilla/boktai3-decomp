#include "global.h"

void *Task_Create(s32, s32);
void Task_SetCallbacks(void *, void *, void *);
s32 GameOver_Initialize(void *);
void Task_Kill(void *);
void GameOver_OnUpdate(void);
void GameOver_OnDestroy(void);
extern void *gUnk_02000210;

void *GameOver_Create(void)
{
    void *r = gUnk_02000210;
    void *q;
    if (r == 0) {
        q = Task_Create(0xb, 0x354);
        if (q != 0) {
            Task_SetCallbacks(q, GameOver_OnUpdate, GameOver_OnDestroy);
            if (GameOver_Initialize(q) < 0) {
                Task_Kill(q);
                return 0;
            }
        }
        r = q;
    }
    return r;
}
