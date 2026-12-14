#include "global.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdatePartColliders(struct SwordComponent *);

static inline u32 Flags(struct SwordComponent *component, u32 mask)
{
    u32 m = mask;
    u32 bits;
    bits = component->motion.entryFlags;
    return bits & m;
}
void Sword_UpdateComponentControl(struct SwordComponent *component)
{
    if (!Flags(component, 16)) {
        if (component->body.responseValue)
            component->body.responseValue--;
        if (component->motion.update)
            Callback_InvokeActor(component, component->motion.update);
        Sword_UpdatePartColliders(component);
        if (component->motion.field168)
            Callback_InvokeActor(component, (void *)component->motion.field168);
    }
}
