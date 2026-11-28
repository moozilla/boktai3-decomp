#include "global.h"
#include "effects/weather/weather_state.h"

void Effect_Remove(void *);

u32 Weather_ClearEffects(struct WeatherState *weather)
{
    struct WeatherParticle *particle;
    s32 i;

    for (i = 0, particle = weather->particles; i < 32; i++, particle++) {
        struct SpriteDrawable *sprite = &particle->sprite;

        if (particle->active != 0) {
            Effect_Remove(sprite);
            particle->active = 0;
        }
    }
}
