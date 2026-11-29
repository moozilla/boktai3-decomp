#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/video/sprite_drawable_api.h"

void Effect_Remove(void *);

int WeatherParticles_Update(struct WeatherState *weather)
{
    struct WeatherParticle *particle;
    s32 i;

    for (i = 0, particle = weather->particles; i < 32; i++, particle++) {
        struct SpriteDrawable *sprite = &particle->sprite;

        if (particle->active) {
            particle->sprite.position = *(particle->endpoint + particle->positions);
            particle->endpoint = 1 - particle->endpoint;
            switch (particle->state) {
                case 0:
                    if (particle->timer > 2) {
                        particle->state = 1;
                        SpriteDrawable_SelectTileFrame(sprite, weather->particleResource, 31);
                        particle->timer = 0;
                    }
                    break;
                case 1:
                    if (particle->timer > 2) {
                        Effect_Remove(sprite);
                        particle->active = 0;
                    }
                    break;
            }
            particle->timer++;
        }
    }
}
