#include "monsters/muspell_head.h"
u32 MuspellHead_UpdateState(struct MuspellHead *);
s32 MuspellHead_Destroy(void *);
s32 MuspellHead_InitializeFromScript(void *, void *);
void *MuspellHead_CreateFromScript(void *p)
{
    void *r = Task_Create(8, sizeof(struct MuspellHead));
    if (r) {
        Task_SetCallbacks(r, (void (*)(void *))MuspellHead_UpdateState,
                          (void (*)(void *))MuspellHead_Destroy);
        if (MuspellHead_InitializeFromScript(r, p) < 0) {
            Task_Kill(r);
            return 0;
        }
        return r;
    }
#ifdef UBFIX
    // falls off the end only when Task_Create failed; r0 still holds its NULL on hardware
    return 0;
#endif
}
