#include "bosses/vanargand/scene_departure_display.h"
#include "effects/screen/background_controller.h"
#include "effects/particles/scene_debris_types.h"

void VanargandHead_UpdateDelayedMovement(struct DepartureActor *, s32);
void BgGfx_LoadTilemapAtPosition(u32, u32, u32);
void ActorDisplay_UpdateScreenAnchor(struct DepartureActor *actor)
{
    s32 y;
    if (!actor->base.locked) {
        struct ScenePoolVec32 *position = &actor->position;
        struct ContactPosition *screen;
        s32 threshold = 0;
        s32 limit = (actor->screenLimit - 180) << 12;
        if (limit)
            threshold = actor->base.actionCallback != (void (*)(void *, int))VanargandHead_UpdateDelayedMovement;
        if (position->x < threshold)
            position->x = limit;
        screen = &actor->screen;
        screen->x = (position->x >> 12) - gSceneCamera->scroll.x;
        y = position->y;
        screen->y = ((position->z + y) >> 12) + 96;
        screen->z = position->z >> 12;
    } else {
        struct ContactPosition anchor;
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
