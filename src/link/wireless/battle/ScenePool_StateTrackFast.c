#include "link/wireless/scene_pool.h"
s32 ScenePool_SelectStateAtPositionLimit(struct ScenePoolEntry *);
s32 ScenePool_ResumeAfterIdle(void *, struct ScenePoolEntry *);
void ScenePool_UpdateSpeedPulse(struct ScenePoolActor *, struct ScenePoolEntry *,
                                const struct ScenePoolSpeedBounds *);
extern const struct ScenePoolSpeedBounds gUnk_086058A0[];
s32 ScenePool_StateTrackFast(void *manager, struct ScenePoolActor *actor,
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
    ScenePoolActor_SetStateFlags(actor, 0x10);
    ScenePool_UpdateSpeedPulse(actor, entry, gUnk_086058A0);
    if (entry->speedControlActive) {
        if (!(actor->controlFlags & 0x200)) {
            s32 metric = entry->unknown5c;
            s32 absolute = metric;
            if (metric < 0)
                absolute = -absolute;
            if (absolute > 0xa000) {
                if (metric > 0)
                    actor->controlFlags |= 0x80;
                else
                    actor->controlFlags |= 0x40;
            }
        }
        history[0]++;
    } else
        history[0] = 0;
    if (!ScenePool_PlayerHasFlag(2) && history[0] > 9) {
        ScenePool_EnterStateAndClearHistory(entry, 6);
        return 0;
    }
    if (entry->stateFrame > 239) {
        if (ScenePool_PlayerHasFlag(2)) {
            s32 sample;
            gRandomIndex = (gRandomIndex + 1) & 0x3ff;
            sample = *((u8 *)RANDOM_TABLE_ADDR + (gRandomIndex << 1));
            if (sample <= 127)
                ScenePool_EnterStateAndClearHistory(entry, 2);
            else
                ScenePool_EnterStateAndClearHistory(entry, 0);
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
