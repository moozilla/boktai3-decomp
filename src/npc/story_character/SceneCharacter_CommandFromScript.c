#include "scene/collision/packed_contact_vector.h"
#include "npc/story_character/scene_character.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/task_manager.h"
s32 SceneCharacter_GetModelId(s32);
s32 SceneCharacter_GetPaletteIndex(s32);
s32 SceneCharacter_GetResourceVariant(s32);
void SceneCharacter_RegisterMessageReceiver(struct SceneActor *, s32);
void Actor_InitBehaviorFromScript(void *, struct SceneActor *);
void DisplayAnimation_SetFlags(void *, u32);
u8 SceneCharacter_GetPathNodeState(struct SceneActor *);
u32 ParticlePool_Create(void);
void SceneCharacter_SetBodyHeight(struct SceneActor *, s32);
void SceneCharacter_OnStateChange(void);
void SceneCharacter_OnFrameUpdate(void);
void SceneCharacter_OnCommandUpdate(void);
void Actor_TickCallbacks(void);
void SceneCharacter_UpdateDisplay(void);
void SceneCharacter_OnDestroy(void);
void Actor_OnIdleUpdate(void);
void Actor_OnHiddenIdleUpdate(void);
void Actor_OnConfiguredAnimationUpdate(void);
void SceneCharacter_IdleTalkable(void);
void SceneCharacter_IdleFaceTarget(void);
void SceneCharacter_IdleTalkablePose(void);
void Zazie_Doze(void);
void Trinity_LieFallen(void);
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
    s32 height;
    if (!gSceneActorListManager ||
        !(npc = Actor_FindById(gSceneActorListManager, Script_GetKeywordValue('n', 0))))
        return -1;
    if (Script_SeekToKeyword('C')) {
        tag = Script_GetValue();
        sound = Script_GetValue();
    }
    if (npc->kind == SCENE_CHARACTER_PHANTOM_SABATA) {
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
        height = SCENE_CHARACTER_HEIGHT_DEFAULT;
        body->positionOffset.x = 0;
        body->positionOffset.y = height;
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
            if (npc->kind == SCENE_CHARACTER_PHANTOM_SABATA) {
                struct SceneActorBody *body;
                npc->work.effects.tag = 1;
                body = &npc->body;
                {
                    s32 height = SCENE_CHARACTER_HEIGHT_FLOATING;
                    body->positionOffset.x = 0;
                    body->positionOffset.y = height;
                    body->positionOffset.z = 0;
                }
                SceneCharacter_SetCommandState(npc, 0x62);
                SceneCharacter_StartMotion(npc, SceneCharacter_IdleFaceTarget, 0x5E);
            } else {
                SceneCharacter_SetCommandState(npc, 6);
                SceneCharacter_StartMotion(npc, Actor_OnConfiguredAnimationUpdate, 7);
            }
            break;
        case 5:
            SceneCharacter_SetCommandState(npc, 0x12);
            SceneCharacter_StartMotion(npc, SceneCharacter_IdleTalkable, 0xF);
            break;
        case 7:
            if (npc->kind == SCENE_CHARACTER_PHANTOM_SABATA) {
                struct SceneActorBody *body;
                npc->work.effects.tag = 1;
                body = &npc->body;
                {
                    s32 height = SCENE_CHARACTER_HEIGHT_FLOATING;
                    body->positionOffset.x = 0;
                    body->positionOffset.y = height;
                    body->positionOffset.z = 0;
                }
                SceneCharacter_SetCommandState(npc, 0x61);
                SceneCharacter_StartMotion(npc, SceneCharacter_IdleTalkablePose, 0x5D);
            } else {
                SceneCharacter_SetCommandState(npc, 0x12);
                SceneCharacter_StartMotion(npc, SceneCharacter_IdleTalkable, 0xF);
            }
            break;
        case 8:
            if (npc->kind == SCENE_CHARACTER_ZAZIE) {
                SceneCharacter_SetCommandState(npc, 0x2A);
                SceneCharacter_StartMotion(npc, Zazie_Doze, 0x28);
            } else if (npc->kind == SCENE_CHARACTER_TRINITY) {
                SceneCharacter_SetCommandState(npc, 0x4E);
                SceneCharacter_StartMotion(npc, Trinity_LieFallen, 0x4A);
            }
            break;
    }
    return 0;
}
