#include "global.h"
#include "link/wireless/scene_pool.h"
#include "bosses/vanargand/scene_departure_display.h"

struct VanargandHeadPlayer {
    u8 pad0[0x8F4];
    u16 flags;
};
struct VanargandHeadScroll {
    u32 a, b, c, d;
};
s32 Player_GetHorizontalVelocity(s32);
void Player_GetWorldPosition(s32, void *);
void SceneTilemap_CopyScrollSourceState(struct VanargandHeadScroll *);
void VanargandHead_ResetDisplayState(struct DepartureActor *);
void VanargandHead_DispatchUpdateCallback(struct DepartureActor *);
void VanargandHead_TickStateCallback(struct DepartureActor *);
void SceneActors_UpdateTargetMetrics(struct DepartureActor *);
void SceneActors_UpdateEffects(struct DepartureActor *);
void Sound_StopSong(u32);
void VanargandHead_UpdateIdleDisplay(struct DepartureActor *);
void VanargandHead_UpdatePresentation(struct DepartureActor *);

static inline u8 PlayerHasFlag(void)
{
    u32 flags;
    if ((*(struct VanargandHeadPlayer **)gParticipantActors)) {
        flags = (*(struct VanargandHeadPlayer **)gParticipantActors)->flags;
        if (flags & 1)
            return 1;
    }
    return 0;
}

static inline void (*VanargandHead_GetCallback(struct DepartureActor *owner))(void *, int)
{
    return owner->base.actionCallback;
}
s32 VanargandHead_Update(void *arg)
{
    struct DepartureActor *actor = arg;
    struct DepartureActor *p = actor;
    struct VanargandHeadScroll scroll[2];
    if (actor->base.locked == 0) {
        u32 flagged = PlayerHasFlag();
        if (flagged == 1 &&
            VanargandHead_GetCallback(p) != (void (*)(void *, int))VanargandHead_UpdateIdleDisplay) {
            p->base.actionCallback = (void (*)(void *, int))VanargandHead_UpdateIdleDisplay;
            p->base.callbackFrame = 0;
            p->base.actionChanged = flagged;
            p->base.reactionPhase = 0;
            p->base.reactionTimer = 0;
            Sound_StopSong(0x590);
        }
        Player_GetWorldPosition(actor->playerIndex, actor->unknown2A4);
        actor->speed = Player_GetHorizontalVelocity(actor->playerIndex);
        SceneTilemap_CopyScrollSourceState(&scroll[1]);
        actor->screenLimit = scroll[1].a;
    }
    SceneActors_UpdateTargetMetrics(p);
    VanargandHead_ResetDisplayState(actor);
    VanargandHead_DispatchUpdateCallback(actor);
    VanargandHead_TickStateCallback(actor);
    if (p->base.locked) {
        u32 mask = 0x40;
        u32 *fp = &p->base.actionFlags;
        *fp |= mask;
    }
    SceneActors_UpdateEffects(p);
    VanargandHead_UpdatePresentation(actor);
    return 0;
}
