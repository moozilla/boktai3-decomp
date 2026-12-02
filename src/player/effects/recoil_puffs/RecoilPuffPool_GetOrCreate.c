#include "player/effects/recoil_puff_sprite.h"
#include "engine/ram.h"

void *Task_Create(u32, u32);
void Task_SetCallbacks(struct RecoilPuffPool *, u32 (*)(struct RecoilPuffPool *),
                       u32 (*)(struct RecoilPuffPool *));
void Task_Kill(void *);

struct RecoilPuffPool *RecoilPuffPool_GetOrCreate(void)
{
    struct RecoilPuffPool *p;
    if (gRisingSpritePool != 0)
        return gRisingSpritePool;
    p = Task_Create(0xa, sizeof(*p));
    if (p != 0) {
        Task_SetCallbacks(p, RecoilPuffPool_UpdateTask, RecoilPuffPool_DestroyTask);
        if (RecoilPuffPool_Init(p) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}
