#include "global.h"
#include "link/wireless/scene_pool.h"
struct Style {
    u16 args[6];
};
static struct Style sScenePoolActorStyles[] = {
    {{0, 0, 0, 4, 7, 0}}, {{0, 0, 1, 5, 7, 0}}, {{0, 0, 1, 2, 0xA, 0}}, {{1, 3, 3, 1, 9, 1}}};
void SceneActorStyle_Initialize(void *, int, int, int, int, int, int, u32, u32);
void ActorAction_InitializeMode(void *, void *, int);
void ScriptRecord_FindAttributeModifier(void *, int);
void ScenePool_InitActorBounds(void *, struct ScenePoolEntry *);
void CharacterModel_SetComponentKeyframes(void *, void *);
void CharacterModel_LoadSecondaryPalette(void *, int);
void ScenePool_InitActorAppearance(struct ScenePoolActor *actor, struct ScenePoolEntry *entry,
                                   u32 a, u32 b)
{
    const struct Style *style = &sScenePoolActorStyles[entry->kind];
    SceneActorStyle_Initialize(&actor->bodyAnimation, style->args[0], style->args[1],
                               style->args[2], style->args[3], style->args[4], style->args[5], a,
                               b);
    ActorAction_InitializeMode(actor, actor, 0);
    ScriptRecord_FindAttributeModifier(actor->attributeModifier, actor->attributeId);
    actor->attributeModifierEnabled = 1;
    ScenePool_InitActorBounds(actor, entry);
    CharacterModel_SetComponentKeyframes(actor, actor->model);
    CharacterModel_LoadSecondaryPalette(actor->model, actor->paletteState);
}
