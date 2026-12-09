#include "monsters/sword/sword_task.h"

void Sword_HandleUnusedComponentState(void);
void Sword_UpdateComponentControl(struct SwordComponent *);
static void (*sSwordComponentHandlers[])() = {
    Sword_HandleUnusedComponentState,
    Sword_UpdateComponentControl,
};

void Sword_UpdateComponents(struct SwordTask *s)
{
    s32 i;
    for (i = 0; i < s->count; i++) {
        struct SwordComponent *e = &s->components[i];
        Callback_InvokeActor(e, sSwordComponentHandlers[e->active]);
    }
}
