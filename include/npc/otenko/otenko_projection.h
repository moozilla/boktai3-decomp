#ifndef GUARD_OTENKO_PROJECTION_H
#define GUARD_OTENKO_PROJECTION_H

#include "npc/otenko/otenko_actor.h"

s32 DisplayAnimation_SetFlags(struct DisplayAnimation *display, u32 mask);

/* Entry switches to screen space. Updating a point preserves the display mode. */
static inline struct OtenkoProjection *OtenkoActor_BeginProjection(struct OtenkoActor *npc,
                                                                   u16 displayFlags)
{
    struct OtenkoProjection *projection = &npc->projection;

    if (displayFlags & DISPLAY_SPRITE_SCREEN_SPACE)
        DisplayAnimation_SetFlags(&npc->display, DISPLAY_SPRITE_SCREEN_SPACE);
    return projection;
}

static inline void OtenkoProjection_SetPosition(struct OtenkoProjection *projection,
                                                const struct ContactPosition *position)
{
    projection->position.x = ((u32)position->x + gSceneCamera->scroll.x) << 12;
    projection->position.z = (u32)position->z << 12;
    projection->position.y = 0;
    projection->height = (u32)position->y << 12;
}

#endif
