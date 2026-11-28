#include "engine/ram.h"
#include "scene/actor/modifier_list.h"

void SceneActorStyle_InitializeFromGameState(u8 *);
void CharacterModel_SetComponentKeyframes(u8 *, struct CharacterPreviewModel *);
void CharacterModel_LoadSecondaryPalette(struct CharacterPreviewModel *, s32);

void ModifierMenu_RefreshPreviewModel(struct ModifierMenu *menu)
{
    u8 *resources = menu->previewResources;
    struct CharacterPreviewModel *model = &menu->preview;
    SceneActorStyle_InitializeFromGameState(menu->previewResources + 0x48);
    CharacterModel_SetComponentKeyframes(resources, model);
    CharacterModel_LoadSecondaryPalette(model, gGameState->unk81A);
}
