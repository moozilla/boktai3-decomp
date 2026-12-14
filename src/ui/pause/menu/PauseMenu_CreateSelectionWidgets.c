#include "global.h"
#include "ui/pause/scene_hud_display.h"

static inline void PauseMenu_SetWidgetPosition(struct ContactPosition *v, s32 x, s32 y, s32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->pad = 0;
}

void PauseMenu_CreateSelectionWidgets(struct SceneHudState *p)
{
    struct ContactPosition primaryPos;
    struct ContactPosition secondaryPos;
    struct ContactPosition tertiaryPos;
    struct ContactPosition pos;
    s32 i;

    PauseMenu_SetWidgetPosition(&primaryPos, 8, 0x88, 0);
    PauseMenu_SetWidgetPosition(&secondaryPos, 0xD8, 0x88, 0);
    PauseMenu_SetWidgetPosition(&tertiaryPos, 0xB8, 0x88, 0);
    for (i = 0; i < 3; i++) {
        AnimSprite_InitLinked(&p->primaryWidgets[i], &p->motionResource, 0x184, 0x10011, 0, 0, 60,
                              &primaryPos.x);
        AnimSprite_InitLinked(&p->secondaryWidgets[i], &p->motionResource, 0xF0, 0x10011, 0, 0, 60,
                              &secondaryPos.x);
        tertiaryPos.y = 0x88 - i * 0x18;
        AnimSprite_InitLinked(&p->tertiaryWidgets[i], &p->motionResource, 0xE7, 0x10011, 0, 0, 60,
                              &tertiaryPos.x);
    }

    PauseMenu_SetWidgetPosition(&pos, 0, 0, 0);
    AnimSprite_InitLinked(&p->extraWidgetsA[0], p->widgetResource, 0x90, 0x10011, 0, 0, 60, &pos.x);
    PauseMenu_SetWidgetPosition(&pos, 0xB0, 0, 0);
    AnimSprite_InitLinked(&p->extraWidgetsA[1], p->widgetResource, 0x90, 0x10011, 0, 0, 60, &pos.x);
    PauseMenu_SetWidgetPosition(&pos, 0xD0, 0, 0);
    AnimSprite_InitLinked(&p->extraWidgetsA[2], p->widgetResource, 0x90, 0x10011, 0, 0, 60, &pos.x);
    PauseMenu_SetWidgetPosition(&pos, 0xC, 0, 0);
    AnimSprite_InitLinked(&p->extraWidgetsB[0], p->widgetResource, 0x90, 0x10011, 0, 0, 60, &pos.x);
    PauseMenu_SetWidgetPosition(&pos, 0xBC, 0, 0);
    AnimSprite_InitLinked(&p->extraWidgetsB[1], p->widgetResource, 0x90, 0x10011, 0, 0, 60, &pos.x);
    PauseMenu_SetWidgetPosition(&pos, 0xDC, 0, 0);
    AnimSprite_InitLinked(&p->extraWidgetsB[2], p->widgetResource, 0x90, 0x10011, 0, 0, 60, &pos.x);
    PauseMenu_SetWidgetPosition(&pos, 0, 0, 0);
    AnimSprite_InitLinked(&p->extraWidgetsC[0], p->widgetResource, 0x8F, 0x10011, 0, 0, 60, &pos.x);
    PauseMenu_SetWidgetPosition(&pos, 0xB0, 0, 0);
    AnimSprite_InitLinked(&p->extraWidgetsC[1], p->widgetResource, 0x8F, 0x10011, 0, 0, 60, &pos.x);
    PauseMenu_SetWidgetPosition(&pos, 0xD0, 0, 0);
    AnimSprite_InitLinked(&p->extraWidgetsC[2], p->widgetResource, 0x8F, 0x10011, 0, 0, 60, &pos.x);
}
