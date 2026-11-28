#include "scene/actor/modifier_list.h"

void ModifierMenu_DestroyDisplayObjects(struct ModifierMenu *);
void CharacterModel_RemoveAnimations(struct CharacterPreviewModel *);
void ModifierMenu_ReleaseTextResources(struct ModifierMenu *);
u32 ModifierMenu_DestroyTask(struct ModifierMenu *menu)
{
    ModifierMenu_DestroyDisplayObjects(menu);
    CharacterModel_RemoveAnimations(&menu->preview);
    ModifierMenu_ReleaseTextResources(menu);
    return 0;
}
