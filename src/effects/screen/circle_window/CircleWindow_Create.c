#include "global.h"
#include "effects/screen/circle_window.h"
#include "engine/ram.h"
u32 Script_GetKeywordValue(u32, u32);
void *Task_Create(u32, u32);
void Task_SetCallbacks(void *, void (*)(void), void (*)(void));
s32 CircleWindow_Initialize(void *, u32);
void Task_Kill(void *);
void CircleWindow_Update(void);
void CircleWindow_Destroy(void);
void *CircleWindow_Create(u32 a)
{
    void *p;
    u32 alternateList = Script_GetKeywordValue('a', 0);
    if (gCircleWindow != 0)
        return (void *)gCircleWindow;
    if (alternateList) {
        p = Task_Create(CIRCLE_WINDOW_ALTERNATE_TASK_LIST, CIRCLE_WINDOW_TASK_SIZE);
    } else {
        p = Task_Create(CIRCLE_WINDOW_DEFAULT_TASK_LIST, CIRCLE_WINDOW_TASK_SIZE);
    }
    if (p != 0) {
        Task_SetCallbacks(p, CircleWindow_Update, CircleWindow_Destroy);
        if (CircleWindow_Initialize(p, (u16)a) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}
