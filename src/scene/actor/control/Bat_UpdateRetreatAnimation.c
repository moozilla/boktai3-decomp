#include "scene/actor/scene_actor_control_phase.h"
#include "player/player.h"
#include "monsters/bat.h"
s32 Mod(s32, s32);
static inline s32 SceneActorControl_TicksSince(s32 now, s32 start)
{
    if (now < start)
        return now + 256 - start;
    return now - start;
}

/*
 * The control during a retreat (installed by Bat_UpdateRetreat): re-arm the attack collider every
 * attackInterval frames, pick the directional animation when the body turns, and end the step
 * once more than maxElapsed ticks of the player's facingChangeEffects have passed.
 */
void Bat_UpdateRetreatAnimation(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    s32 elapsed;
    s32 now;
    s32 start;
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered)) {
        bat->startTick = gPlayers[0]->facingChangeEffects;
        SceneActorAnimation_SelectDirectionalEntry((struct RoomActor *)actor, 1);
        bat->savedDirection = actor->base.body.direction;
    }
    if (!Mod(actor->base.frameCounter, bat->attackInterval)) {
        struct ContactCollider *collider = &actor->base.colliderB;
        collider->flags &= ~CONTACT_COLLIDER_DISABLED;
    }
    start = bat->startTick;
    now = gPlayers[0]->facingChangeEffects;
    elapsed = SceneActorControl_TicksSince(now, start);
    bat->elapsed = elapsed;
    if ((u8)elapsed > bat->maxElapsed)
        actor->base.stepDone = 1;
    else if (bat->savedDirection != actor->base.body.direction) {
        SceneActorAnimation_SelectDirectionalEntry((struct RoomActor *)actor, 1);
        bat->savedDirection = actor->base.body.direction;
    } else
        actor->base.restart = 0;
}
