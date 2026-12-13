#include "engine/engine_pause.h"
#include "scene/actor/modifier_list.h"
#include "engine/ram.h"
#include "scene/areas/area_effect_link.h"
void ActorSprite_InitPartDrawings(u8 *, struct CharacterPreviewModel *, u32);
void ModifierMenu_RefreshPreviewModel(struct ModifierMenu *);
void CharacterPreview_PositionParts(u8 *, struct CharacterPreviewModel *,
                                    struct ModifierPreviewOrigin *, u32);
void CharacterModel_SetAnimationFlags(struct CharacterPreviewModel *, s32);
void CharacterModel_SetComponentRenderMode(struct CharacterPreviewModel *, s32);
void CharacterModel_InitPalettes(struct CharacterPreviewModel *, s32);
static inline s16 ModifierMenu_GetPreviewActorId(struct AreaEffectLinkState *session)
{
    if (!session)
        return -1;
    return session->localPlayer;
}
void ModifierMenu_InitializePreview(struct ModifierMenu *menu)
{
    struct ModifierPreviewOrigin origin;
    origin.x = 48;
    origin.y = 80;
    origin.z = 0;
    if (Engine_PauseBits(0x800))
        menu->preview.playerIndex = ModifierMenu_GetPreviewActorId(gLinkSession);
    else
        menu->preview.playerIndex = 0;
    ActorSprite_InitPartDrawings(menu->previewResources, &menu->preview, 0x3D99);
    ModifierMenu_RefreshPreviewModel(menu);
    CharacterPreview_PositionParts(menu->previewResources, &menu->preview, &origin, 0);
    CharacterModel_SetAnimationFlags(&menu->preview, 16);
    CharacterModel_SetComponentRenderMode(&menu->preview, 1);
    CharacterModel_InitPalettes(&menu->preview, gGameState->bikeColor);
}
