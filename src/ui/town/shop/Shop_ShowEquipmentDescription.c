#include "global.h"
#include "ui/town/shop_panel.h"
#include "ui/town/equipment_descriptor.h"
// Shows the selected owned or catalog equipment graphic; description text and comparison widgets; sibling of Shop_ShowItemDescription and Shop_ShowConsu
void Inventory_GetEquipmentDescriptor(s32, void *);
void Shop_PrepareEquipmentDescriptor(struct Shop *, struct EquipmentDescriptor *);
void Presentation_ApplyGraphicData(void *, void *);
void Presentation_ApplyGraphicSettings(void *, const void *);
void Presentation_ApplyPackedGraphicData(const void *, const void *);
u32 Presentation_SelectGraphicResource(void *);
void Shop_ShowEquipmentDescription(struct Shop *panel)
{
    struct EquipmentDescriptor descriptor;
    struct SceneValueEquipment fallback;
    struct SceneValueEquipment *entry;
    struct EquipmentDescriptor *data;
    if (panel->grid.selection <= 15) {
        entry = Inventory_GetEquipmentEntry(panel->grid.selection);
        if (entry->kind == 0xFF) {
            data = 0;
        } else {
            Inventory_GetEquipmentDescriptor(panel->grid.selection, &descriptor);
            data = &descriptor;
        }
    } else if (panel->grid.selection <= 23) {
        s32 kind = panel->catalog[panel->grid.selection - 16 + panel->page * 8];
        entry = 0;
        if (kind >= 0) {
            descriptor = *(struct EquipmentDescriptor *)Equipment_GetDefinition(kind);
            data = &descriptor;
            descriptor.modifierA = 0;
            descriptor.modifierB = 0;
            descriptor.modifierC = 0;
            Shop_PrepareEquipmentDescriptor(panel, data);
        } else {
            data = 0;
        }
    } else {
        data = 0;
        entry = 0;
    }
    if (!data) {
        panel->display.sprites[SCENE_PANEL_BANNER].flags |= 1;
        MessageWindow_Clear();
        ScrollingDialogue_ClearScript();
    } else {
        u32 resource;
        if (!entry) {
            fallback.condition = 500;
            resource = Presentation_SelectGraphicResource(&fallback);
        } else
            resource = Presentation_SelectGraphicResource(entry);
        panel->display.sprites[SCENE_PANEL_BANNER].flags &= ~1;
        Anim_LoadKeyframe(&panel->display.sprites[SCENE_PANEL_BANNER], &panel->display.gridResource,
                          (u16)resource, 1);
        MessageWindow_SetMessageTable(panel->equipmentText);
        MessageWindow_SetBounds(2, 16, 28, 2);
        Presentation_ApplyGraphicData(&descriptor, panel->suffixText);
        if (entry)
            Presentation_ApplyGraphicSettings(entry, panel->equipmentText);
        else
            Presentation_ApplyPackedGraphicData(&descriptor, panel->equipmentText);
    }
    SceneInputPanel_ShowItemComparison(&panel->display.sprites[SCENE_PANEL_COMPARISON],
                                       &panel->display.sprites[SCENE_PANEL_COMPARISON + 1 * 3],
                                       &panel->display.widgetResource, data, -1);
    SceneInputPanel_ShowAttributeComparison(&panel->display.sprites[SCENE_PANEL_COMPARISON + 2 * 3],
                                            &panel->display.sprites[SCENE_PANEL_COMPARISON + 3 * 3],
                                            &panel->display.sprites[SCENE_PANEL_COMPARISON + 4 * 3],
                                            &panel->display.widgetResource, -1);
}
