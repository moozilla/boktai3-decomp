#include "global.h"
#include "effects/weather/weather_state.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "engine/math/monster_particle_random.h"
#include "player/player.h"
#include "engine/video/sprite_drawable_api.h"
#include "scene/terrain/terrain_sampling.h"

// confidence=low: creates weather particles with two terrain-adjusted endpoints.
u32 Weather_TestFlags(u32, u32);
s32 Mod(s32, s32);

s32 Weather_SpawnTerrainParticles(struct WeatherState *weather, s32 count, s32 delay,
                                  s32 delayRange)
{
    struct Player *player = gPlayers[0];
    s32 i;
    s32 j;

    if (Weather_TestFlags(weather->flags, 4))
        return 0;
    if (weather->particleDelay) {
        weather->particleDelay--;
        return 0;
    }
    for (i = 0; i < count; i++) {
        struct WeatherParticle *particle = weather->particles;

        for (j = 0; j < 32; j++, particle++) {
            if (!particle->active) {
                struct SpriteDrawable *sprite;
                const u16 *table;

                particle->state = 0;
                particle->timer = 0;
                particle->endpoint = 0;
                table = gRandomTable;
                particle->positions[0].x = (ParticleRandom_ReadDirectSample(table) & 0xFFF) +
                                           (u16)player->body.position.x - 0x800;
                particle->positions[0].z = (ParticleRandom_ReadDirectSample(table) & 0xFFF) +
                                           (u16)player->body.position.z - 0x800;
                particle->positions[0].y = Terrain_SampleHeight(&particle->positions[0]);
                table = gRandomTable;
                particle->positions[1].x = (ParticleRandom_ReadDirectSample(table) & 0xFFF) +
                                           (u16)player->body.position.x - 0x800;
                particle->positions[1].z = (ParticleRandom_ReadDirectSample(table) & 0xFFF) +
                                           (u16)player->body.position.z - 0x800;
                particle->positions[1].y = Terrain_SampleHeight(&particle->positions[1]);
                sprite = &particle->sprite;
                sprite->position = *(particle->positions + particle->endpoint);
                SpriteDrawable_SelectTileFrame(sprite, weather->particleResource, 30);
                sprite->priority = 1;
                sprite->flags &= ~1;
                Effect_LinkToList(sprite, 0);
                particle->active = 1;
                break;
            }
        }
    }
    weather->particleDelay = delay;
    if (delayRange) {
        gRandomIndex = (gRandomIndex + 1) & 0x3FF;
        weather->particleDelay += Mod(*(gRandomIndex + gRandomTable), delayRange);
    }
    return 0;
}
