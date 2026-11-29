#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/video/anim_sprite.h"
// confidence=low: refreshes inventory icons and equipped-slot markers.
struct SceneHud {
    u8 unknown0[0x4D90];
    u8 markers[16];
};
void PauseMenu_SetSpritePalette(void *, u32);
void PauseMenu_ClearSpriteFlags(void *, u32, u32);
void PauseMenu_AddSpriteFlags(void *, u32, u32);
void PauseMenu_SetSpritePosition(void *, u32, s32, s32);
s32 Inventory_GetEquipmentId(u32);
s32 ItemRecord_MeetsLevelRequirement(u32);
s32 Inventory_CanAssignEquipment(u32);
s32 Inventory_IsEquipmentAssigned(u32);
static inline void SceneHud_ClearMarkerSlots(s32 j, u8 *slots, u32 mask)
{
    do {
        u32 value = slots[j];
        value |= mask;
        slots[j] = value;
        j++;
    } while (j < 8);
}
void SceneHud_RefreshEquipmentIcons(struct SceneHudState *p, u32 mode)
{
    s32 i;
    s32 markers;
    u32 offset;
    struct AnimSprite *widget;
    u8 *flagBase;
    SceneHud_ClearMarkerSlots(0, ((struct SceneHud *)p)->markers, 255);
    markers = 0;
    i = 0;
    widget = &p->categoryWidgets[10];
    offset = 0;
    flagBase = (u8 *)p;
    for (; i < 16; i++) {
        s32 id = Inventory_GetEquipmentId(i);
        if (id == 255)
            AnimSprite_Hide(widget);
        else {
            u32 widgetOffset = 0x17E0;
            ((struct AnimSprite *)(flagBase + widgetOffset))->flags &= ~1;
            widgetOffset += offset;
            Anim_LoadKeyframe((u8 *)p + widgetOffset, &p->motionResource, (u16)(id + 0xF0), 0);
            if (((mode == 0) && (!ItemRecord_MeetsLevelRequirement(i))) ||
                ((mode == 1) && (!Inventory_CanAssignEquipment(i))))
                PauseMenu_SetSpritePalette(widget, 0x374);
            else
                PauseMenu_SetSpritePalette(widget, 0x373);
            if (Inventory_IsEquipmentAssigned(i)) {
                PauseMenu_ClearSpriteFlags(p, markers + 30, 1);
                PauseMenu_SetSpritePosition(p, markers + 30, widget->position.x,
                                            widget->position.y);
                ((struct SceneHud *)p)->markers[markers] = i;
                markers++;
            }
        }
        widget++;
        offset += 0x60;
        flagBase += 0x60;
    }
    for (; markers <= 15; markers++)
        PauseMenu_AddSpriteFlags(p, markers + 30, 1);
}
