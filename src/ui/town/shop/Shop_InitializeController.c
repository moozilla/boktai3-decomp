#include "ui/town/shop_lifecycle.h"
void Shop_BuildUnlockedEquipmentCatalog(struct Shop *);
void Shop_BuildAccessoryCatalog(struct Shop *);
void Shop_BuildUnlockedItemCatalog(struct Shop *);
void Shop_ReadScriptCatalog(struct Shop *);
void Shop_InitCatalogBackground(struct Shop *, u32);
void Shop_InitPanel(struct Shop *, u32);
void Shop_InitMessageBox(struct Shop *);
void Shop_ReadCompletionScript(struct Shop *);
void ScreenTransition_SendCommand(u32, u32, u32, u32, u32, u32, u32);
void Shop_RefreshCatalogDisplay(struct Shop *);
void Sound_PlaySong(u32);
void SceneInputPanel_RequestAction(struct Shop *, void (*)(struct Shop *));
void Shop_WaitForController(struct Shop *);
s32 Shop_InitializeController(struct Shop *owner)
{
    owner->messageText = 0;
    owner->equipmentText = 0;
    owner->equipmentLabel = 0;
    owner->itemText = 0;
    owner->accessoryText = 0;
    owner->mode = 4;
    owner->modeIndex = 0;
    owner->interactionFlags = 0;
    owner->purchased = 0;
    owner->sold = 0;
    owner->page = 0;
    owner->pageCount = 1;
    owner->itemPageCount = 0;
    switch (owner->catalogMode) {
        case 0:
            Shop_BuildUnlockedEquipmentCatalog(owner);
            owner->itemPageCount = owner->pageCount;
            break;
        case 2:
            Shop_BuildAccessoryCatalog(owner);
            owner->itemPageCount = owner->pageCount;
            break;
        case 1:
        default:
            Shop_BuildUnlockedItemCatalog(owner);
            owner->itemPageCount = owner->pageCount;
            break;
        case 3:
        case 4:
            Shop_ReadScriptCatalog(owner);
            break;
    }
    Shop_InitCatalogBackground(owner, owner->catalogMode);
    Shop_InitPanel(owner, owner->catalogMode);
    Shop_InitMessageBox(owner);
    Shop_ReadCompletionScript(owner);
    ScreenTransition_SendCommand(2, 5, 4, 4, 4, 0xffff, 0);
    Shop_RefreshCatalogDisplay(owner);
    Sound_PlaySong(0x118);
    SceneInputPanel_RequestAction(owner, Shop_WaitForController);
    return 0;
}
