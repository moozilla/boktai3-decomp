#include "link/wireless/scene_pool.h"

s32 ScenePool_SelectStateAtPositionLimit(struct ScenePoolEntry *);
s32 ScenePool_ResumeAfterIdle(void *, struct ScenePoolEntry *);
void ScenePool_UpdateSpeedPulse(struct ScenePoolActor *, struct ScenePoolEntry *,
                                const struct ScenePoolSpeedBounds *);
extern const struct ScenePoolSpeedBounds gScenePoolSpeedBoundsSlow[];
s32 ScenePool_StateTrackAdaptive(void *manager, struct ScenePoolActor *actor,
                                 struct ScenePoolEntry *entry)
{
    u32 *history = entry->history;
    if (entry->stateEntered) {
        entry->stateEntered = 0;
        history[0] = 0;
        entry->speedControlActive = 0;
        entry->turnStep = 0x200;
    }
    if (ScenePool_SelectStateAtPositionLimit(entry))
        return 0;
    if (ScenePool_ResumeAfterIdle(actor, entry))
        return 0;
    ScenePoolActor_SetStateFlags(actor, SCENE_POOL_ACTOR_DRIVEN);
    ScenePool_UpdateSpeedPulse(actor, entry, gScenePoolSpeedBoundsSlow);
    if (entry->speedControlActive) {
        if (!(actor->controlFlags & SCENE_POOL_CONTROL_BOOST)) {
            if (abs(entry->direction) > 0x1e000) {
                if (abs(entry->unknown5c) > 0xa000) {
                    if (entry->unknown5c > 0)
                        actor->controlFlags |= SCENE_POOL_CONTROL_LATERAL_POSITIVE;
                    else
                        actor->controlFlags |= SCENE_POOL_CONTROL_LATERAL_NEGATIVE;
                }
            } else {
                if (abs(entry->unknown5c) <= 0x9fff) {
                    if (entry->unknown5c > 0)
                        actor->controlFlags |= SCENE_POOL_CONTROL_LATERAL_NEGATIVE;
                    else
                        actor->controlFlags |= SCENE_POOL_CONTROL_LATERAL_POSITIVE;
                }
            }
        }
        history[0]++;
    } else
        history[0] = 0;
    if (!ScenePool_PlayerHasFlag(2) && history[0] > 9) {
        switch (entry->kind) {
            case 0:
            case 1:
                ScenePool_EnterStateAndClearHistory(entry, 5);
                break;
            case 2:
                if (entry->mode == 0)
                    ScenePool_EnterStateAndClearHistory(entry, 5);
                else
                    ScenePool_EnterStateAndClearHistory(entry, 7);
                break;
            case 3:
                ScenePool_EnterStateAndClearHistory(entry, 7);
                break;
        }
        return 0;
    }
    if (entry->stateFrame > 239) {
        if (ScenePool_PlayerHasFlag(2)) {
            s32 sample;
            gRandomIndex = (gRandomIndex + 1) & 0x3ff;
            sample = *((u8 *)RANDOM_TABLE_ADDR + (gRandomIndex << 1));
            if (sample <= 127) {
                ScenePool_EnterStateAndClearHistory(entry, 2);
            } else {
                ScenePool_EnterStateAndClearHistory(entry, 0);
            }
        } else if (entry->direction > 0) {
            ScenePool_EnterStateAndClearHistory(entry, 1);
        } else {
            ScenePool_EnterStateAndClearHistory(entry, 2);
        }
        return 0;
    }
    entry->stateFrame++;
    return 0;
}
