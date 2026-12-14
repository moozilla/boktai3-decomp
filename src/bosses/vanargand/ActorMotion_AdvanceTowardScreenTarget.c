#include "global.h"
#include "bosses/vanargand/scene_departure_display.h"
#include "effects/screen/background_controller.h"
#include "effects/particles/scene_debris_types.h"
s32 Player_GetHorizontalVelocity(s32);
s32 ActorMotion_AdvanceTowardScreenTarget(struct DepartureActor *actor, s32 target)
{
    struct ScenePoolVec32 *position;
    struct ContactPosition *screen;
    s32 y;
    if (target - actor->screen.x < 0 || (actor->screen.x > 60 && target <= 60))
        actor->acceleration = -128;
    else
        actor->acceleration = 128;
    Player_GetHorizontalVelocity(actor->playerIndex);
    actor->velocity += actor->acceleration;
    if (actor->velocity > 0x6000)
        actor->velocity = 0x6000;
    if (actor->velocity < 0x2000)
        actor->velocity = 0x2000;
    position = &actor->position;
    position->x += actor->velocity;
    actor->position.z = actor->fixedZ;
    screen = &actor->screen;
    screen->x = (position->x >> 12) - gSceneCamera->scroll.x;
    y = position->y;
    screen->y = ((position->z + y) >> 12) + 96;
    screen->z = position->z >> 12;
    if (screen->x > 160) {
        position->x -= actor->velocity;
        actor->velocity = 0;
    }
    return 0;
}
