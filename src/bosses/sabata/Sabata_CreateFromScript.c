#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
void *SceneActors_GetBySlot(u32);
s32 Sabata_InitFromScript(struct Sabata *, u32);
void SceneActor_UpdateUnlessPaused(void *);
void SceneActor_DestroyComponents(void *);

/* Script command: create Sabata in the boss slot its script names (keyword t, default 2), or
 * return the one already there. */
struct Sabata *Sabata_CreateFromScript(u32 argument)
{
    struct Sabata *sabata;
    sabata = SceneActors_GetBySlot(Script_GetKeywordValue('t', 2));
    if (sabata != 0)
        return sabata;
    sabata = Task_Create(9, sizeof(struct Sabata));
    if (sabata != 0) {
        Task_SetCallbacks(sabata, SceneActor_UpdateUnlessPaused, SceneActor_DestroyComponents);
        if (Sabata_InitFromScript(sabata, argument) < 0) {
            Task_Kill(sabata);
            return 0;
        }
    }
    return sabata;
}
