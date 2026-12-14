#include "global.h"
#include "bosses/vanargand/scene_departure_display.h"
#include "effects/screen/background_controller.h"
#include "effects/particles/scene_debris_types.h"
static inline void ProjectToScreen(struct ScenePoolVec32 *pos, struct ContactPosition *screen)
{
    screen->x = (pos->x >> 12) - gSceneCamera->scroll.x;
    {
        s32 y = pos->y;
        screen->y = ((pos->z + y) >> 12) + 96;
        screen->z = pos->z >> 12;
    }
}
s32 SceneMover_StepPastScreenX(struct DepartureActor *input, s32 target, s32 speed)
{
    struct DepartureActor *actor = input;
    s32 delta = target - actor->screen.x;
    struct ContactPosition screen;
    if (delta < 0)
        actor->velocity = -speed;
    else
        actor->velocity = speed;
    actor->position.x += actor->velocity;
    actor->position.z = actor->fixedZ;
    ProjectToScreen(&actor->position, &screen);
    if (delta < 0) {
        if (screen.x < target)
            return 1;
    } else {
        if (screen.x > target)
            return 1;
    }
    return 0;
}
