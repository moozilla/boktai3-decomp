#include "system/inventory/accessory.h"
#include "ui/widgets/scene_input_compare.h"
#include "ui/hud/scene_hud_map.h"
#include "ui/widgets/scene_input_grid.h"
void SceneInputPanel_ShowItemComparison(struct AnimSprite *primary, struct AnimSprite *secondary,
                                        struct AnimSpriteResource *resource,
                                        const struct SceneInputItemDescriptor *candidate,
                                        s32 referenceIndex)
{
    s32 digits[3];
    struct SceneInputItemDescriptor equipped;
    u32 converted[4];
    s32 primaryValue, secondaryValue;
    const struct AccessoryDefinition *reference;
    s32 value, i, comparison;
    primaryValue = 0;
    secondaryValue = 0;
    if (referenceIndex < 0)
        reference = 0;
    else
        reference = GameState_GetAccessoryDefinition(referenceIndex);
    SceneInputPanel_GetEquippedValues(&primaryValue, &secondaryValue, &equipped, 0);
    if (candidate) {
        Inventory_InitEquipmentEntryFromDescriptor(candidate, converted);
        value = Player_EvaluateItemStatA(converted, reference);
        comparison = 0;
        if (value > primaryValue)
            comparison = 1;
        else if (value < primaryValue)
            comparison = 2;
        SceneInputPanel_SplitThreeDigits(value, digits);
    } else {
        if (primaryValue > 0) {
            Inventory_InitEquipmentEntryFromDescriptor(&equipped, converted);
            value = Player_EvaluateItemStatA(converted, reference);
        } else
            value = 0;
        comparison = 0;
        if (value > primaryValue)
            comparison = 1;
        else if (value < primaryValue)
            comparison = 2;
        SceneInputPanel_SplitThreeDigits(value, digits);
    }
    if (primaryValue > 0 || candidate) {
        s32 offset;
        SceneHud_FillDigitBacking(primary->position.x >> 3, primary->position.y >> 3, 3);
        offset = comparison * 10;
        for (i = 0; i < 3; i++) {
            primary[i].flags &= ~1;
            Anim_LoadKeyframe(&primary[i], resource, (u16)(digits[i] + offset), 1);
        }
    } else {
        SceneHud_FillEmptyDigitRow(primary->position.x >> 3, primary->position.y >> 3, 3);
        for (i = 0; i < 3; i++)
            primary[i].flags |= 1;
    }
    SceneInputPanel_SplitThreeDigits(secondaryValue, digits);
    if (secondaryValue > 0 && !candidate) {
        s32 offset;
        SceneHud_FillDigitBacking(secondary->position.x >> 3, secondary->position.y >> 3, 3);
        offset = 0;
        for (i = 0; i < 3; i++) {
            secondary[i].flags &= ~1;
            Anim_LoadKeyframe(&secondary[i], resource, (u16)(digits[i] + offset), 1);
        }
    } else {
        SceneHud_FillEmptyDigitRow(secondary->position.x >> 3, secondary->position.y >> 3, 3);
        for (i = 0; i < 3; i++)
            secondary[i].flags |= 1;
    }
}
