#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "ui/town/shop_item_values.h"
void SceneHud_HideEquipmentDescription(void *);
u32 Inventory_GetEquipmentId(u32);
void ActionRecord_CopyFromEntry(void *, void *);
void PauseMenu_ClearSpriteFlags(void *, s32, u32);
u32 Presentation_SelectGraphicResource(void *);
s32 MessageWindow_SetDisplayMode(s32);
s32 MessageWindow_SetMessageTable(const void *);
s32 MessageWindow_SetBounds(s32, s32, s32, s32);
void Presentation_ApplyGraphicData(void *, void *);
void ScrollingDialogue_RequestShow(void);
void Presentation_ApplyGraphicSettings(void *, const void *);
void SceneHud_ShowEquipmentDetails(struct SceneHudState *p)
{
    u8 values[0x20];
    struct SceneValueEquipment *equipment;
    if (p->actionCursor > 15 || Inventory_GetEquipmentId(p->actionCursor) == 0xff) {
        SceneHud_HideEquipmentDescription(p);
    } else {
        equipment = Inventory_GetEquipmentEntry(p->actionCursor);
        ActionRecord_CopyFromEntry(equipment, values);
        PauseMenu_ClearSpriteFlags(p, 0x3b, 1);
        Anim_LoadKeyframe(&p->actionAnimation, &p->motionResource,
                          (u16)Presentation_SelectGraphicResource(equipment), 1);
        MessageWindow_SetDisplayMode(1);
        MessageWindow_SetMessageTable(p->timedMessageScript);
        MessageWindow_SetBounds(2, 0x10, 0x1c, 2);
        Presentation_ApplyGraphicData(values, p->unknownA44);
        ScrollingDialogue_RequestShow();
        Presentation_ApplyGraphicSettings(equipment, p->timedMessageScript);
    }
}
