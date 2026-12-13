#include "npc/otenko/otenko_projection.h"

void Otenko_UpdateProjectedVisible(void *, struct OtenkoActor *);

void Otenko_EnterProjectedIdle(void *unused, struct OtenkoActor *npc)
{
    struct OtenkoProjection *projection = &npc->projection;

    DisplayAnimation_SetFlags(&npc->display, DISPLAY_SPRITE_SCREEN_SPACE);

    OtenkoProjection_SetPosition(projection, &npc->body.position);
    /* The entry path reloads body Y and writes height a second time before the ground effect. */
    projection->height = (u32)npc->body.position.y << 12;
    GroundEffect_Initialize(&npc->groundEffect, &projection->position, 0);

    OtenkoActor_SetCommandState(npc, 0x22);
    /* Steering: without this grouping loop the projection pointer and the zero swap r4/r5. */
    do {
        OtenkoActor_EnterUpdate(npc, (void (*)(void))Otenko_UpdateProjectedVisible, 0x1F);
    } while (0);
}
