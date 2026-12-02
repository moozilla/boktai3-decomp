#ifndef GUARD_SCENE_EVENT_DISPATCH_H
#define GUARD_SCENE_EVENT_DISPATCH_H
#include "engine/task.h"
#include "scene/actor/scene_event_types.h"
struct SceneEventDispatchTask;
struct SceneEventDispatchState {
    struct Task task;                       /* 0x00 */
    s16 scene, step;                        /* 0x18 */
    u16 queued;                             /* 0x1C */
    u8 advance, changed;                    /* 0x1E */
    u16 onFinish;                           /* 0x20 */
    u8 scriptCount, active;                 /* 0x22 */
    u8 phase, unused25[3];                  /* 0x24: message buffer being read */
    u16 ids[16], scripts[16];               /* 0x28 */
    s32 delay, unknown6C, signal;           /* 0x68 */
    struct SceneMessageReceiver *receivers; /* 0x74 */
    struct SceneMessageReceiver self;       /* 0x78 */
};

/* 0x0200047C */
extern struct SceneEventDispatchState *gSceneEventDispatchState;
u32 SceneMessages_SetPendingTrigger(struct SceneEventReceiver *, struct SceneEventCommand *);
void SceneAudioEvent_PlaySong(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                              struct SceneEventCommand *);
void SceneAudioEvent_StartSongDirect(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                                     struct SceneEventCommand *);
void SceneAudioEvent_StartTrackedSong(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                                      struct SceneEventCommand *);
void SceneAudioEvent_FadeInChannel10(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                                     struct SceneEventCommand *);
void SceneAudioEvent_PauseChannel10(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                                    struct SceneEventCommand *);
void SceneAudioEvent_FadeOutChannel10(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                                      struct SceneEventCommand *);
void SceneAudioEvent_StartChannel12(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                                    struct SceneEventCommand *);
void SceneAudioEvent_FadeInChannel12(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                                     struct SceneEventCommand *);
void SceneAudioEvent_PauseChannel12(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                                    struct SceneEventCommand *);
void SceneAudioEvent_FadeOutChannel12(struct SceneEventDispatchTask *, struct SceneEventReceiver *,
                                      struct SceneEventCommand *);
#endif
