#include "global.h"
#include "engine/ram.h"

void *Task_Create(u32, u32);
void Task_SetCallbacks(void *, void (*)(void), void (*)(void));
s32 PlayerSlotDisplay_Initialize(struct PlayerSlotDisplay *);
void Task_Kill(void *);
void PositionEffectDisplay_UpdateSources(void);
void PositionEffectDisplay_Destroy(void);

struct PlayerSlotDisplay *PositionEffectDisplay_Create(void)
{
    struct PlayerSlotDisplay *p;
    if (gSpriteSlots != 0)
        return gSpriteSlots;
    p = Task_Create(0xa, 0x19c);
    if (p != 0) {
        Task_SetCallbacks(p, PositionEffectDisplay_UpdateSources, PositionEffectDisplay_Destroy);
        if (PlayerSlotDisplay_Initialize(p) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}
