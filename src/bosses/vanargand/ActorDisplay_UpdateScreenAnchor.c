#include "bosses/vanargand/scene_departure_display.h"
#include "effects/screen/background_controller.h"
#include "effects/particles/scene_debris_types.h"

void VanargandHead_UpdateDelayedMovement(struct DepartureActor *, s32);
void BgGfx_LoadTilemapAtPosition(u32, u32, u32);
void ActorDisplay_UpdateScreenAnchor(struct DepartureActor *actor)
{
    if (!actor->motionMode) {
        struct ScenePoolVec32 *position = &actor->position;
        struct SceneVec *screen;
        s32 threshold = 0;
        s32 limit = (actor->screenLimit - 180) << 12;
        if (limit != 0)
            threshold = actor->callback != (void (*)(void *))VanargandHead_UpdateDelayedMovement;
        if (position->x < threshold)
            position->x = limit;
        screen = &actor->screen;
        screen->x = (position->x >> 12) - gSceneCamera->x;
        {
            s32 y = position->y;
            screen->y = ((position->z + y) >> 12) + 96;
        }
        screen->z = position->z >> 12;
    } else {
        struct SceneVec anchor;
        anchor.x = actor->position.x;
        anchor.y = actor->position.y;
        anchor.z = 0;
        actor->screen.x = anchor.x;
        actor->screen.y = 0;
    }
    if (actor->cameraActive) {
        s32 x = actor->screen.x;
        s32 origin = actor->shakeStrength + 160;
        BgGfx_LoadTilemapAtPosition(1, origin - x, 88 - actor->jitter);
    } else {
        s32 x = actor->screen.x;
        s32 origin = actor->shakeStrength + 160;
        BgGfx_LoadTilemapAtPosition(3, origin - x, 88 - actor->jitter);
    }
}
