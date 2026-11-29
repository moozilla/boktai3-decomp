#include "global.h"
#include "ui/results/actor_marker_pool.h"

struct MarkerPool *Task_Create(u32, u32);
void Task_SetCallbacks(struct MarkerPool *, void (*)(void), void (*)(void));
s32 PanelSpritePool_Init(struct MarkerPool *);
void Task_Kill(struct MarkerPool *);
void ActorMarkerPool_UpdateMarkers(void);
void ActorMarkerPool_Destroy(void);

struct MarkerPool *ActorMarkerPool_EnsureSingleton(void)
{
    struct MarkerPool *pool;
    if (gPanelSpritePool != 0)
        return gPanelSpritePool;
    pool = Task_Create(0xa, sizeof(struct MarkerPool));
    if (pool != 0) {
        Task_SetCallbacks(pool, ActorMarkerPool_UpdateMarkers, ActorMarkerPool_Destroy);
        if (PanelSpritePool_Init(pool) < 0) {
            Task_Kill(pool);
            return 0;
        }
    }
    return pool;
}
