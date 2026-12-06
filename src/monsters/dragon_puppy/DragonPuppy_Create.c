#include "monsters/dragon_puppy.h"
s32 DragonPuppy_UpdateCombat(struct DragonPuppy *);
s32 DragonPuppy_OnTaskDestroy(void *);
s32 DragonPuppy_InitializeFromScript(void *, void *);
void *DragonPuppy_Create(void *p)
{
    void *r = Task_Create(8, sizeof(struct DragonPuppy));
    if (r) {
        Task_SetCallbacks(r, (void (*)(void *))DragonPuppy_UpdateCombat,
                          (void (*)(void *))DragonPuppy_OnTaskDestroy);
        if (DragonPuppy_InitializeFromScript(r, p) < 0) {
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
