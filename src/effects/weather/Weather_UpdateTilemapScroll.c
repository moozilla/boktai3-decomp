#include "global.h"
#include "engine/video/render.h"
#include "engine/engine.h"
#include "engine/math/monster_particle_random.h"
#include "effects/weather/weather_state.h"
// confidence=low: scrolls weather tilemap layers and adjusts their randomized drift.
s32 SceneTilemap_GetScrollDelta(void);
s32 Div(s32, s32);
void BgGfx_LoadTilemapSimple(u32, u32, u32, u32, u32);
void Weather_UpdateTilemapScroll(struct WeatherState *p)
{
    s32 x;
    s32 y;
    s32 pixelX, pixelY, tileX, tileY;
    p->scroll += SceneTilemap_GetScrollDelta();
    x = ((s16 *)gCameraOrigin)[0] + gCamera.offsetX + p->scroll;
    y = ((s16 *)gCameraOrigin)[1] + gCamera.offsetY;
    if (!p->driftTimer) {
        p->driftTimer = (ParticleRandom_ReadDirectSample(gRandomTable) & 127) + 128;
        if (p->alternateScroll)
            p->targetDrift = (ParticleRandom_ReadSample(gRandomTable) & 3) - 1;
        else
            p->targetDrift = (ParticleRandom_ReadSample(gRandomTable) & 7) - 1;
    } else
        p->driftTimer--;
    if (!(p->frame & 15)) {
        if (p->drift < p->targetDrift)
            p->drift++;
        else if (p->drift > p->targetDrift)
            p->drift--;
    }
    if (p->alternateScroll) {
        if (p->frame & 1) {
            p->scrollX[0] += 2;
            p->scrollX[0] += p->drift;
            p->scrollY[0] -= 4;
            p->scrollY[0] -= p->drift;
        } else {
            p->scrollX[1] += 3;
            p->scrollX[1] += p->drift;
            p->scrollY[1] -= 8;
            p->scrollY[1] -= p->drift;
        }
    } else {
        if (p->frame & 1) {
            p->scrollX[0] += 3;
            p->scrollX[0] += p->drift;
            p->scrollY[0] -= 8;
            p->scrollY[0] -= p->drift;
        } else {
            p->scrollX[1] += 6;
            p->scrollX[1] += p->drift;
            p->scrollY[1] -= 16;
            p->scrollY[1] -= p->drift;
        }
    }
    pixelX = (x + p->scrollX[p->tilemapLayer]) & 255;
    pixelY = (y + p->scrollY[p->tilemapLayer]) & 255;
    tileX = Div(x - 128, 8);
    tileY = Div(y - 128, 8) & ~1;
    BgGfx_LoadTilemapSimple(1, tileX, tileY, pixelX, pixelY);
}
