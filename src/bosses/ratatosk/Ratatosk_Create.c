#include "global.h"
#include "bosses/ratatosk/ratatosk.h"
void *SceneActors_GetBySlot(u32 slot);
s32 Ratatosk_Update(struct Ratatosk *p);
u32 Ratatosk_Destroy(struct Ratatosk *p);
s32 Ratatosk_InitializeFromScript(struct Ratatosk *, u32);
/* Script object 'Ratatosk': at most one, in boss slot 4. */
struct Ratatosk *Ratatosk_Create(u32 id)
{
    struct Ratatosk *p = SceneActors_GetBySlot(4);
    if (p)
        return p;
    p = Task_Create(8, sizeof(struct Ratatosk));
    if (p) {
        Task_SetCallbacks(p, (void (*)(void *))Ratatosk_Update, (void (*)(void *))Ratatosk_Destroy);
        if (Ratatosk_InitializeFromScript(p, id) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}
