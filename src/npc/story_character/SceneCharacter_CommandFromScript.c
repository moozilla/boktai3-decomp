#include "npc/story_character/scene_character.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/task_manager.h"
struct PackedVec {
    u32 x : 16;
    u32 y : 16;
    u32 z : 16;
    u32 pad : 16;
};
s32 SceneCharacter_GetModelId(s32);
s32 SceneCharacter_GetPaletteIndex(s32);
s32 SceneCharacter_GetResourceVariant(s32);
void SceneCharacter_RegisterMessageReceiver(struct SceneActor *, s32);
void Actor_InitBehaviorFromScript(void *, struct SceneActor *);
void DisplayAnimation_SetFlags(void *, u32);
u8 SceneCharacter_GetPathNodeState(struct SceneActor *);
u32 ParticlePool_Create(void);
void SceneNpc_SetKindMotionVector(struct SceneActor *, s32);
void SceneCharacter_OnStateChange(void);
void SceneNpc_UpdateCommands(void);
void SceneCharacter_OnCommandUpdate(void);
void Actor_TickCallbacks(void);
void SceneCharacter_UpdateDisplay(void);
void SceneCharacter_OnDestroy(void);
void Actor_OnIdleUpdate(void);
void Actor_OnHiddenIdleUpdate(void);
void Actor_OnConfiguredAnimationUpdate(void);
void StoryCharacter_SimpleStep(void);
void StoryCharacter_UpdateTargetTurn(void);
void StoryCharacter_StartAnimStep(void);
void StoryCharacter_StartKind5Animation9AndAttach(void);
void StoryCharacter_StartAndMaybeFinishAnim(void);
/* Registry routine F9D7: commands the scene character named -n. For kind 29,
   -C sets its tag and sound choice (as in place_character) and resets its
   speed; -i restarts a behavior as in SceneCharacter_PlaceFromScript. Returns
   -1 when there is no such character. */
s32 SceneCharacter_CommandFromScript(void)
{
    s32 tag = 0;
    s32 sound = 0x34;
    struct SceneActor *npc;
    struct SceneActorBody *body;
    s32 speed;
    if (!gSceneActorListManager ||
        !(npc = Actor_FindById(gSceneActorListManager, Script_GetKeywordValue('n', 0))))
        return -1;
    if (Script_SeekToKeyword('C')) {
        tag = Script_GetValue();
        sound = Script_GetValue();
    }
    if (npc->kind == 0x1D) {
        struct SceneCharacterEffects *x = &npc->work.effects;
        x->fadeCounter = 0;
        x->fadeMode = tag;
        x->bankB = 0x34;
        if (sound == 1)
            sound = 0x174;
        else if (sound == 9)
            sound = 0x16F;
        else
            sound = 0x34;
        x->bankA = sound;
        x->tag = 0;
        body = &npc->body;
        speed = 400;
        body->positionOffset.x = 0;
        body->positionOffset.y = speed;
        body->positionOffset.z = 0;
    }
    switch (Script_GetKeywordValue('i', 0)) {
        case 0:
            SceneCharacter_SetCommandState(npc, 1);
            SceneCharacter_StartMotion(npc, Actor_OnIdleUpdate, 2);
            break;
        case 1:
            SceneCharacter_SetCommandState(npc, 0);
            SceneCharacter_StartMotion(npc, Actor_OnHiddenIdleUpdate, 1);
            DisplayAnimation_SetFlags(&npc->drawable.common.kind, 1);
            Actor_DisableShadow(npc);
            break;
        case 2:
            npc->controlled = 1;
            if (npc->routeId >= 0) {
                SceneCharacter_SetCommandState(npc, SceneCharacter_GetPathNodeState(npc));
                SceneCharacter_StartMotion(npc, Actor_OnIdleUpdate, 2);
            } else {
                SceneCharacter_SetCommandState(npc, 6);
                SceneCharacter_StartMotion(npc, Actor_OnConfiguredAnimationUpdate, 7);
            }
            /* No break: the original falls into case 4, which overwrites the state just
             * chosen (see docs/BUGS.md; SceneCharacter_PlaceFromScript breaks here). */
        case 4:
            SceneCharacter_SetCommandState(npc, 6);
            SceneCharacter_StartMotion(npc, Actor_OnConfiguredAnimationUpdate, 7);
            break;
        case 6:
            if (npc->kind == 0x1D) {
                struct SceneActorBody *body;
                npc->work.effects.tag = 1;
                body = &npc->body;
                {
                    s32 speed = 0x210;
                    body->positionOffset.x = 0;
                    body->positionOffset.y = speed;
                    body->positionOffset.z = 0;
                }
                SceneCharacter_SetCommandState(npc, 0x62);
                SceneCharacter_StartMotion(npc, StoryCharacter_UpdateTargetTurn, 0x5E);
            } else {
                SceneCharacter_SetCommandState(npc, 6);
                SceneCharacter_StartMotion(npc, Actor_OnConfiguredAnimationUpdate, 7);
            }
            break;
        case 5:
            SceneCharacter_SetCommandState(npc, 0x12);
            SceneCharacter_StartMotion(npc, StoryCharacter_SimpleStep, 0xF);
            break;
        case 7:
            if (npc->kind == 0x1D) {
                struct SceneActorBody *body;
                npc->work.effects.tag = 1;
                body = &npc->body;
                {
                    s32 speed = 0x210;
                    body->positionOffset.x = 0;
                    body->positionOffset.y = speed;
                    body->positionOffset.z = 0;
                }
                SceneCharacter_SetCommandState(npc, 0x61);
                SceneCharacter_StartMotion(npc, StoryCharacter_StartAnimStep, 0x5D);
            } else {
                SceneCharacter_SetCommandState(npc, 0x12);
                SceneCharacter_StartMotion(npc, StoryCharacter_SimpleStep, 0xF);
            }
            break;
        case 8:
            if (npc->kind == 5) {
                SceneCharacter_SetCommandState(npc, 0x2A);
                SceneCharacter_StartMotion(npc, StoryCharacter_StartKind5Animation9AndAttach, 0x28);
            } else if (npc->kind == 0x1B) {
                SceneCharacter_SetCommandState(npc, 0x4E);
                SceneCharacter_StartMotion(npc, StoryCharacter_StartAndMaybeFinishAnim, 0x4A);
            }
            break;
    }
    return 0;
}
