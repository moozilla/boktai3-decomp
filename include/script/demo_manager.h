#ifndef GUARD_SCRIPT_DEMO_MANAGER_H
#define GUARD_SCRIPT_DEMO_MANAGER_H

#include "engine/engine.h"
#include "scene/actor/scene_event_dispatch.h"

struct SceneMessageReceiver *SceneMessages_FindReceiver(struct SceneEventDispatchState *, u32 id, u32 kind);
u32 SceneMessages_LinkReceiver(struct SceneEventDispatchState *, struct SceneMessageReceiver *);
u32 SceneMessages_UnlinkReceiver(struct SceneEventDispatchState *, struct SceneMessageReceiver *);
s32 SceneMessages_Enqueue(struct SceneEventDispatchState *, struct SceneEventCommand *);
void SceneMessages_SwapBuffers(struct SceneEventDispatchState *);
void SceneMessages_RunScript(struct SceneEventDispatchState *, struct SceneEventReceiver *,
                             struct SceneEventCommand *);
void SceneMessages_SetDelay(struct SceneEventDispatchState *, struct SceneEventReceiver *,
                            struct SceneEventCommand *);
void SceneMessages_SetSignal(struct SceneEventDispatchState *, struct SceneEventReceiver *,
                             struct SceneEventCommand *);
s32 SceneMessages_Dispatch(struct SceneEventDispatchState *);
s32 SceneMessages_Update(struct SceneEventDispatchState *);
u32 SceneMessages_Destroy(struct SceneEventDispatchState *);
s32 SceneMessages_Initialize(struct SceneEventDispatchState *, s32 id);
struct SceneEventDispatchState *SceneMessages_Create(s32 id);
s32 SceneMessages_RegisterReceiver(struct SceneMessageReceiver *, s32 id, s32 kind);
s32 SceneMessages_UnregisterReceiver(struct SceneMessageReceiver *);
s32 SceneMessages_RequestAdvance(void);
s32 SceneMessages_FindScript(s32 id);
s32 SceneMessages_Send(struct SceneEventCommand *);
s32 SceneMessages_ScriptStart(void);
s32 SceneMessages_Stop(void);
s32 SceneMessages_ConsumeSignal(void);
s32 SceneMessages_IsActive(void);
struct SceneEventCommand *SceneMessages_GetEventMessage(s32 scene, s32 step, u32 index);

#endif
