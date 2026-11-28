#include "global.h"
#include "bosses/vanargand/scene_departure_display.h"
#include "effects/screen/background_controller.h"
#include "effects/particles/scene_debris_types.h"
s32 Player_GetHorizontalVelocity(s32);
s32 SceneMover_ApproachScreenX(struct DepartureActor *actor, s32 target)
{
    s32 delta = target - actor->screen.x;
    if ((u32)(delta + 4) <= 8) {
        if (!actor->displacementTimer)
            actor->velocity = Player_GetHorizontalVelocity(actor->playerIndex);
        actor->acceleration = 0;
        actor->displacementTimer = 1;
    } else {
        if (delta < 0) {
            if (actor->velocity > 0)
                actor->acceleration = -512;
            else
                actor->acceleration = -128;
        } else {
            if (actor->velocity < 0)
                actor->acceleration = 512;
            else
                actor->acceleration = 128;
        }
        actor->displacementTimer = 0;
    }
    actor->velocity += actor->acceleration;
    {
        s32 limit = Player_GetHorizontalVelocity(actor->playerIndex) + 0x2000;
        if (actor->velocity > limit)
            actor->velocity = limit;
        if (actor->velocity < 0x2000)
            actor->velocity = 0x2000;
    }
    {
        struct ScenePoolVec32 *position = &actor->position;
        struct SceneVec *screen;
        position->x += actor->velocity;
        actor->position.z = actor->fixedZ;
        screen = &actor->screen;
        screen->x = (position->x >> 12) - gSceneCamera->x;
        {
            s32 y = position->y;
            screen->y = ((position->z + y) >> 12) + 96;
        }
        screen->z = position->z >> 12;
        if (screen->x > 160) {
            position->x -= actor->velocity;
            actor->velocity = 0;
        }
    }
    return 0;
}
