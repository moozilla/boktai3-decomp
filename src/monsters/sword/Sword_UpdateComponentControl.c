#include "global.h"
#include "monsters/sword/sword_task.h"

void Ivy_UpdatePartColliders(struct SwordComponent *);

static inline u32 Flags(struct SwordComponent *component, u32 mask)
{
    u32 m = mask;
    u32 bits;
    bits = component->entryFlags;
    return bits & m;
}
void Sword_UpdateComponentControl(struct SwordComponent *component)
{
    if (!Flags(component, 16)) {
        if (component->body.responseValue)
            component->body.responseValue--;
        if (component->update)
            Callback_InvokeActor(component, component->update);
        Ivy_UpdatePartColliders(component);
        if (component->field168)
            Callback_InvokeActor(component, (void *)component->field168);
    }
}
