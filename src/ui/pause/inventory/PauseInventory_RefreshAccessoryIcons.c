#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
// confidence=low: refreshes inventory icons and equipped-slot markers.
struct PauseInventory {
    struct SceneHudState hud;
    u8 equippedAccessorySlots[4];
};
s32 Inventory_GetAccessoryId(u32);
s32 GameState_IsAccessorySlotEquipped(u32);
void PauseMenu_SetSpritePalette(void *, u32);
void PauseMenu_ClearSpriteFlags(void *, u32, u32);
void PauseMenu_AddSpriteFlags(void *, u32, u32);
void PauseMenu_SetSpritePosition(void *, u32, s32, s32);
void PauseInventory_RefreshAccessoryIcons(struct PauseInventory *p)
{
    s32 i;
    s32 markers;
    struct AnimSprite *animSprite;
    struct AnimSprite *equippedWidget;
    s32 accessorySlot;
    for (i = 0; i < 4; i++)
        p->equippedAccessorySlots[i] |= 255;

    markers = 0;
    i = 0;
    accessorySlot = i;
    animSprite = &p->hud.categoryWidgets[10];
    do {
        s32 id = Inventory_GetAccessoryId(accessorySlot);
        if (id == -1)
            AnimSprite_Hide(animSprite);
        else {
            AnimSprite_Show(animSprite);
            Anim_LoadKeyframe(animSprite, &p->hud.motionResource, (u16)(id + 0x121), 0);
            PauseMenu_SetSpritePalette(animSprite, 0x373);
            if (GameState_IsAccessorySlotEquipped(accessorySlot)) {
                PauseMenu_ClearSpriteFlags(p, markers + 30, 1);
                PauseMenu_SetSpritePosition(p, markers + 30, animSprite->position.x,
                                            animSprite->position.y);
                p->equippedAccessorySlots[markers] = accessorySlot;
                markers++;
            }
        }
        animSprite++;
        accessorySlot++;
    } while (accessorySlot <= 15);
    for (; markers <= 15; markers++)
        PauseMenu_AddSpriteFlags(p, markers + 30, 1);

    i = 0;
    equippedWidget = &p->hud.categoryWidgets[26];
    for (i = 0; i < 4; i++) {
        struct GameState *state = gGameState;
        s32 id;
        if (*(state->equippedAccessorySlots + i) < 0) {
            PauseMenu_AddSpriteFlags(p, i + 26, 1);
        } else {
            id = Inventory_GetAccessoryId(*(state->equippedAccessorySlots + i));
            if (id < 0) {
                PauseMenu_AddSpriteFlags(p, i + 26, 1);
            } else {
                PauseMenu_ClearSpriteFlags(p, i + 26, 1);
                PauseMenu_SetSpritePosition(p, i + 26, (i * 24) + 8, 104);
                Anim_LoadKeyframe(equippedWidget, &p->hud.motionResource, (u16)(id + 0x121), 0);
                PauseMenu_SetSpritePalette(equippedWidget, 0x373);
            }
        }
        equippedWidget++;
    }
}
