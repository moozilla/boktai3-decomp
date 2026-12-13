#ifndef GUARD_SCENE_EVENT_DISPATCH_H
#define GUARD_SCENE_EVENT_DISPATCH_H
#include "scene/actor/scene_event_state.h"

struct SceneEventDispatchTask;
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
