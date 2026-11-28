#include "global.h"
#include "engine/video/render.h"

struct VanargandTrailPart {
    u8 unknown0[0x2C];
    u8 trailOrigin[0x86];
    s16 trailActive;
};
void TransientSprite_Spawn(void *, void *, s32, s32, s32, s32);

void Vanargand_EmitPartTrail(struct VanargandTrailPart *p)
{
    if ((*(s32 *)&gEnginePauseFlags) <= 0 && p->trailActive != 0)
        TransientSprite_Spawn(p, p->trailOrigin, 8, 0x200, -1, 0);
}
