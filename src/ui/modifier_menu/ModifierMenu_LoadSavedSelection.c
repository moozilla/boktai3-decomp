#include "scene/actor/modifier_list.h"
void Modifier_LoadFirstSource(struct ModifierSelection *);
void Modifier_LoadSecondSource(struct ModifierSelection *, const struct ModifierSelection *);
void Modifier_LoadThirdSource(struct ModifierSelection *);
void Modifier_LoadFourthSource(struct ModifierSelection *);
void Modifier_AddSelection(struct ModifierSelection *, u32);
void ModifierMenu_CommitFirstSource(struct ModifierMenu *);
void ModifierMenu_CommitSecondSource(struct ModifierMenu *);
void ModifierMenu_CommitThirdSource(struct ModifierMenu *);
void ModifierMenu_CommitFourthSource(struct ModifierMenu *);
void ModifierMenu_CommitSelection(struct ModifierMenu *);
void ModifierMenu_ReconcileSelection(struct ModifierMenu *);
void ModifierMenu_CommitSecondarySource(struct ModifierMenu *);
void ModifierMenu_LoadSavedSelection(struct ModifierMenu *menu)
{
    struct ModifierSelection *pending = &menu->pending;
    s32 i;
    pending->sourceIds[0] = gGameState->bikeParts[BIKE_FRONT];
    Modifier_LoadFirstSource(pending);
    pending->sourceIds[1] = gGameState->bikeParts[BIKE_BODY];
    Modifier_LoadSecondSource(pending, &menu->current);
    pending->sourceIds[2] = gGameState->bikeParts[BIKE_TIRE];
    Modifier_LoadThirdSource(pending);
    pending->sourceIds[3] = gGameState->bikeParts[BIKE_SPECIAL];
    Modifier_LoadFourthSource(pending);
    pending->count = 0;
    for (i = 0; i < 4; i++) {
        if (*(gGameState->bikeOptions + i) >= 0)
            Modifier_AddSelection(pending, *(gGameState->bikeOptions + i));
    }
    pending->selectedId = gGameState->bikeOptions[0];
    if (pending->selectedId < 0)
        pending->selectedId = 0;
    pending->secondaryId = gGameState->bikeColor;
    ModifierMenu_CommitFirstSource(menu);
    ModifierMenu_CommitSecondSource(menu);
    ModifierMenu_CommitThirdSource(menu);
    ModifierMenu_CommitFourthSource(menu);
    ModifierMenu_CommitSelection(menu);
    ModifierMenu_ReconcileSelection(menu);
    ModifierMenu_CommitSecondarySource(menu);
}
