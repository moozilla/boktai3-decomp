#include "scene/actor/scene_actor_control.h"
#include "system/game_state/game_state.h"
#include "system/clock/sun_clock_state.h"

static inline u8 MatchesScene(s32 scene, struct GameState *state)
{
    if (state->region == scene)
        return 1;
    return 0;
}
u32 SceneActorControl_IsEnabledForScene(struct SceneActorControlSlot *slot)
{
    u32 phase = gSunClock.phase;
    if (phase != SUN_PHASE_NIGHT && phase != SUN_PHASE_PRE_SUNRISE && phase != SUN_PHASE_POST_SUNSET &&
        (gGameState->flags868 & 2) &&
        MatchesScene(slot->scene, gGameState))
        return 1;
    return 0;
}
