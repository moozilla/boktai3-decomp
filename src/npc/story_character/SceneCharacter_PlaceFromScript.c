#include "npc/story_character/scene_character.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/task_manager.h"
#include "scene/collision/packed_contact_vector.h"
#include "scene/motion/scene_facing.h"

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
void StoryCharacter_StartKind5Animation9AndAttach(void);
void Trinity_LieFallen(void);
/* Registry routine 8EA3 (GCL place_character): creates a scene character
   named -n of kind -k (default 9) at -p x y z facing -d. -C gives two
   values for kind 29 (a tag and a sound choice). The model, palette
   and setup depend on the kind; -i picks the starting behavior (0-8). */
void SceneCharacter_PlaceFromScript(void)
{
    s16 k2 = 0;
    s32 name;
    s32 kind;
    s32 extra;
    s32 model;
    void *manager;
    s32 colorA;
    s32 sound;
    s32 k, palette, key, flags, behavior;
    s32 angle;
    struct DisplayAnimationKeyframes *keyframes;
    s32 speed;

    struct SceneActor *npc;
    struct PackedContactVector position;
    colorA = 0;
    sound = 0x34;
    manager = gSceneActorListManager;
    if (!manager) {
        return;
    }
    name = Script_GetKeywordValue('n', 0);
    kind = Script_GetKeywordValue('k', 9);
    k = kind - SCENE_CHARACTER_FIRST_KIND;
    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
    } else {
        position.x = 0;
        position.y = 0;
        position.z = 0;
    }
    angle = Script_GetKeywordValue('d', 0);
    if (Script_SeekToKeyword('C')) {
        colorA = Script_GetValue();
        sound = Script_GetValue();
    }
    model = SceneCharacter_GetModelId(k);
    palette = SceneCharacter_GetPaletteIndex(k);
    extra = SceneCharacter_GetResourceVariant(k);
    if (kind == SCENE_CHARACTER_SEQUENCE_FIGURE) {
        flags = 1;
        key = 0x3D95;
    } else {
        flags = 2;
        key = 0;
    }
    npc = Actor_Allocate(name, kind);
    if (!npc) {
        return;
    }
    if (Actor_InitMotion(npc, name, &position, angle) < 0) {
        return;
    }
    if (Actor_InitDrawable(npc, flags, model, key, k2) < 0) {
        return;
    }
    if (palette >= 0) {
        if (k == SCENE_CHARACTER_PHANTOM_SABATA - SCENE_CHARACTER_FIRST_KIND) {
            CpuSet(gPaletteBankData + palette * 32, npc->workPalette, 0x04000008);
            npc->defaultPaletteBank = palette;
            npc->paletteBank = palette;
            keyframes = &npc->drawable.common.resource.keyframes;
            keyframes->sprite.palette = npc->workPalette;
            npc->drawable.common.resource.keyframes.sprite.paletteBank = palette;
        } else {
            Actor_SetDefaultPaletteBank(npc, palette);
        }
    }
    if (k == SCENE_CHARACTER_PHANTOM_SABATA - SCENE_CHARACTER_FIRST_KIND) {
        struct SceneCharacterEffects *x = &npc->work.effects;
        x->particleHandle = ParticlePool_Create();
        x->fadeCounter = 0;
        x->fadeMode = colorA;
        x->bankB = 0x34;
        if (sound == 1) {
            sound = 0x174;
        } else if (sound == 9) {
            sound = 0x16F;
        } else {
            sound = 0x34;
        }
        x->bankA = sound;
    } else if (k == SCENE_CHARACTER_CARMILLA - SCENE_CHARACTER_FIRST_KIND) {
        struct SceneCharacterEffects *x = &npc->work.effects;
        x->tag = 1;
        x->fadeCounter = 0;
        x->fadeMode = 0;
    }
    Actor_InitShadow(npc, (u32)npc->drawable.common.position, 1, 0, 0x40);
    SceneCharacter_RegisterMessageReceiver(npc, name);
    npc->body.direction = angle;
    npc->facing8 = SceneFacing_EightWay(angle);
    npc->facing4 = SceneFacing_FourWay(angle);
    Task_SetManager(SceneCharacter_OnStateChange, (void **)&npc->query);
    Task_SetManager(SceneCharacter_OnFrameUpdate, (void **)&npc->callbacks[0]);
    Task_SetManager(SceneCharacter_OnCommandUpdate, (void **)&npc->callbacks[1]);
    Task_SetManager(Actor_TickCallbacks, (void **)&npc->callbacks[2]);
    Task_SetManager(SceneCharacter_UpdateDisplay, (void **)&npc->callbacks[3]);
    Task_SetManager(SceneCharacter_OnDestroy, (void **)&npc->destroy);
    Actor_InitResources(manager, npc, model, extra);
    Actor_LinkToManager(manager, npc);
    Actor_InitBehaviorFromScript(manager, npc);
    behavior = Script_GetKeywordValue('i', 0);

    switch (behavior) {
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
            break;
        case 4:
            SceneCharacter_SetCommandState(npc, 6);
            SceneCharacter_StartMotion(npc, Actor_OnConfiguredAnimationUpdate, 7);
            break;
        case 6:
            if (npc->kind == SCENE_CHARACTER_PHANTOM_SABATA) {
                struct SceneActorBody *body;
                npc->work.effects.tag = 1;
                body = &npc->body;
                speed = 0x210;
                body->positionOffset.x = 0;
                body->positionOffset.y = speed;
                body->positionOffset.z = 0;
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
                    s32 speed = 0x210;
                    body->positionOffset.x = 0;
                    body->positionOffset.y = speed;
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
                SceneCharacter_StartMotion(npc, StoryCharacter_StartKind5Animation9AndAttach, 0x28);
            } else if (npc->kind == SCENE_CHARACTER_TRINITY) {
                SceneCharacter_SetCommandState(npc, 0x4E);
                SceneCharacter_StartMotion(npc, Trinity_LieFallen, 0x4A);
            }
            break;
    }

    if (npc->drawable.common.kind == 1) {
        Actor_PlayAnimationEntry(npc, 0, 0, 0, 0);
    }
    SceneCharacter_SetBodyHeight(npc, kind);
}
