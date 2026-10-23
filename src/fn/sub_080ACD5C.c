#include "global.h"

extern const u8 gUnk_0824E20C[];
s32 SceneActor_TryLaunchSelectedItem(u8 *);
void Vorn_BeginResponsePursuit(u8 *, u32, const u8 *, u32);

void Vorn_OnScriptActionRequest(u32 a, u32 b, u8 *p)
{
    u8 *q = *(u8 **)(p + 0x3d0);
    switch (SceneActor_TryLaunchSelectedItem(q)) {
        case 0:
            *(u16 *)(q + 0x682) = 1;
        case 1:
            Vorn_BeginResponsePursuit(p, 1, gUnk_0824E20C, 0x4a);
            break;
    }
}
