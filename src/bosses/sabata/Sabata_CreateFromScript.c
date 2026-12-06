#include "bosses/sabata/sabata_actor_state.h"
u8 *Task_Create(u32, u32);
s32 Script_GetKeywordValue(u32, u32);
u8 *SceneActors_GetBySlot(u32);
void Task_SetCallbacks(u8 *, void (*)(void), void (*)(void));
s32 Sabata_InitFromScript(u8 *, u32);
void Task_Kill(u8 *);
void SceneActor_UpdateUnlessPaused(void);
void SceneActor_DestroyComponents(void);
u8 *Sabata_CreateFromScript(u32 a)
{
    u8 *p;
    p = SceneActors_GetBySlot(Script_GetKeywordValue(0x74, 2));
    if (p != 0)
        return p;
    p = Task_Create(9, sizeof(struct SabataActorState));
    if (p != 0) {
        Task_SetCallbacks(p, SceneActor_UpdateUnlessPaused, SceneActor_DestroyComponents);
        if (Sabata_InitFromScript(p, a) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}
