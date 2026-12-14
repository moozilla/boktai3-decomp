#include "bosses/count/count.h"
#include "scene/actor/scene_actors.h"

int Count_Update(struct Count *count);
int Count_Destroy(struct Count *count);
int Count_InitFromScript(struct Count *count, u32 id);

/* Script command: create the Count unless boss slot 0 already holds one. */
void *Count_Create(u32 id)
{
    void *count = SceneActors_GetBySlot(0);
    if (count)
        return count;
    count = Task_Create(8, sizeof(struct Count));
    if (count) {
        Task_SetCallbacks(count, Count_Update, Count_Destroy);
        if (Count_InitFromScript(count, id) < 0) {
            Task_Kill(count);
            return 0;
        }
    }
    return count;
}
