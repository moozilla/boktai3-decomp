#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/engine.h"
#include "engine/video/sprite_drawable_api.h"
// Called by Weather_Initialize: loads particle resource 0x1C1C and initializes the 32 weather particle sprites inactive with origin -4,-4

s32 Weather_InitParticles(struct WeatherState *weather)
{
    s32 i;
    struct WeatherParticle *particle;

    weather->particleResource = AnimData_FindEntry(0x1C1C);
    weather->particleDelay = 0;
    weather->unknown66 = 0;
    for (i = 0, particle = weather->particles; i < 32; i++, particle++) {
        struct SpriteDrawable *sprite = &particle->sprite;

        particle->active = 0;
        particle->timer = 0;
        particle->state = 0;
        Effect_Initialize(sprite, weather->particleResource, 1);
        Effect_SetOrigin(sprite, -4, -4);
        SpriteDrawable_SelectTileFrame(sprite, weather->particleResource, 30);
    }
    return 0;
}
