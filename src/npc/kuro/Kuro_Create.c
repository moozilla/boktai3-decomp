#include "npc/manager/scene_actor_lifecycle.h"
#include "npc/story_character/scene_character.h"
#include "engine/ram.h"
#include "engine/task_manager.h"
#include "scene/collision/packed_contact_vector.h"
#include "scene/motion/scene_facing.h"

/* Kuro uses the first halfword of the per-actor state as an animation group. */
struct KuroState {
    u16 tag;
    u8 unknown2[0x14];
    u16 field16;
    void *attachment;
    s32 paletteBlendFrames;
};

void SceneMessages_RegisterReceiver(void *, int, int);
int Actor_InitBehaviorFromScript(void *, struct SceneActor *);
s32 DisplayAnimation_SetFlags(struct DisplayAnimation *, u32);
int SceneCharacter_GetPathNodeState(struct SceneActor *);
void Actor_OnIdleUpdate(void);
void Actor_OnHiddenIdleUpdate(void);
void Actor_OnConfiguredAnimationUpdate(void);
void Kuro_EnterRequestedState(void);
void Kuro_OnFrameUpdate(void);
void Kuro_OnBehaviorUpdate(void);
void Kuro_TickStateAndPalette(void);
void Kuro_OnVisibilityUpdate(void);
void Kuro_DispatchReceiverCallback(void);
void Kuro_EnterIdleFacing(void);
void Kuro_UpdateState17AnimationA(void);

static inline s32 Kuro_InitActor(struct SceneNpc **out, s32 name, s32 variant,
                                 const struct ContactPosition *position, s32 angle, s32 model,
                                 u32 tag)
{
    struct SceneActor *actor;
    struct KuroState *state;
    s32 status = 0;

    actor = Actor_Allocate(name, variant);
    if (!actor || Actor_InitMotion(actor, name, position, angle) < 0 ||
        Actor_InitDrawable(actor, 2, model, 0, 0) < 0) {
        status = -1;
    } else {
        state = (struct KuroState *)actor->unknown20;
        state->tag = tag;
        state->field16 = 0;
        state->attachment = NULL;
        state->paletteBlendFrames = 0;
        *out = (struct SceneNpc *)actor;
    }
    return status;
}

/* Creates a scene NPC (model E00E) named -n, variant -k (default 2), at -p
   facing -d, keeping tag (0 or 1, from its two registry callers) at +0x20;
   behavior -i (0, 1, 2, 4, 8) as in Otenko_CreateFromScript. */
void Kuro_Create(u32 tag)
{
    s32 model = 0xE00E;
    struct SceneActorManager *manager = gSceneActorListManager;
    struct SceneActorBody *body;
    s32 height;
    s32 name;
    s32 variant;
    s32 angle;
    struct SceneNpc *npc;
    struct PackedContactVector position;

    if (!manager)
        return;

    name = Script_GetKeywordValue('n', 0);
    variant = Script_GetKeywordValue('k', 2);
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

    if (Kuro_InitActor(&npc, name, variant, (const struct ContactPosition *)&position, angle,
                       model, tag) < 0)
        return;

    body = &npc->body;
    height = SCENE_NPC_SHORT_MOTION_OFFSET;
    body->positionOffset.x = 0;
    body->positionOffset.y = height;
    body->positionOffset.z = 0;
    Actor_InitShadow((struct SceneActor *)npc, (s32)npc->display.position, 1, 0, 0x40);
    SceneMessages_RegisterReceiver(&npc->receiver, name, 5);
    npc->body.direction = angle;
    npc->facing8 = SceneFacing_EightWay(angle);
    npc->facing4 = SceneFacing_FourWay(angle);

    Task_SetManager(Kuro_EnterRequestedState, &npc->callbacks[5]);
    Task_SetManager(Kuro_OnFrameUpdate, &npc->callbacks[0]);
    Task_SetManager(Kuro_OnBehaviorUpdate, &npc->callbacks[1]);
    Task_SetManager(Kuro_TickStateAndPalette, &npc->callbacks[2]);
    Task_SetManager(Kuro_OnVisibilityUpdate, &npc->callbacks[3]);
    Task_SetManager(Kuro_DispatchReceiverCallback, &npc->callbacks[4]);
    npc->targetAngle = angle;

    Actor_InitResources(manager, (struct SceneActor *)npc, model, 0);
    Actor_LinkToManager(manager, (struct SceneActor *)npc);
    Actor_InitBehaviorFromScript(manager, (struct SceneActor *)npc);

    switch (Script_GetKeywordValue('i', 0)) {
        case 0:
            SceneNpc_SetCommandState(npc, 1);
            SceneNpc_EnterUpdate(npc, Kuro_EnterIdleFacing, 2);
            break;
        case 1:
            SceneNpc_SetCommandState(npc, 0);
            SceneNpc_EnterUpdate(npc, Actor_OnHiddenIdleUpdate, 1);
            DisplayAnimation_SetFlags(&npc->display, 1);
            Actor_DisableShadow((struct SceneActor *)npc);
            break;
        case 2:
            npc->controlled = 1;
            if (npc->routeId >= 0) {
                SceneNpc_SetCommandState(npc,
                                         SceneCharacter_GetPathNodeState((struct SceneActor *)npc));
                SceneNpc_EnterUpdate(npc, Actor_OnIdleUpdate, 2);
            } else {
                SceneNpc_SetCommandState(npc, 6);
                SceneNpc_EnterUpdate(npc, Actor_OnConfiguredAnimationUpdate, 7);
            }
            break;
        case 8:
            SceneNpc_SetCommandState(npc, 0x15);
            SceneNpc_EnterUpdate(npc, Kuro_UpdateState17AnimationA, 0x12);
            break;
        case 4:
            SceneNpc_SetCommandState(npc, 6);
            SceneNpc_EnterUpdate(npc, Actor_OnConfiguredAnimationUpdate, 7);
            break;
    }
}
