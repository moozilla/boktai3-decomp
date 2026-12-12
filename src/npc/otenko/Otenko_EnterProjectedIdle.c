#include "npc/otenko/otenko_projection.h"

void Otenko_UpdateProjectedVisible(void *, struct OtenkoActor *);

void Otenko_EnterProjectedIdle(void *unused, struct OtenkoActor *npc)
{
    struct OtenkoProjection *projection =
        OtenkoActor_BeginProjection(npc, DISPLAY_SPRITE_SCREEN_SPACE);

    OtenkoProjection_SetPosition(projection, &npc->body.position);
    /* The entry path reloads body Y and writes height a second time before the ground effect. */
    projection->height = (u32)npc->body.position.y << 12;
    GroundEffect_Initialize(&npc->groundEffect, &projection->position, 0);

    OtenkoActor_SetCommandState(npc, 0x22);
    OtenkoActor_EnterUpdate(npc, (void (*)(void))Otenko_UpdateProjectedVisible, 0x1F);
}
