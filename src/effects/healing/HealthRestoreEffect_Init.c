#include "effects/healing/healing_effect.h"
#include "engine/engine_globals.h"
#include "engine/video/render.h"
#include "ui/hud/damage_number_display.h"

s32 HealthRestoreEffect_Init(struct HealthRestoreEffect *effect, struct Player *owner)
{
    struct ContactPosition position;
    const struct ContactPosition *world;
    struct ContactPosition *screen;
    s32 scaledSum;
    s32 x, z, sum, vertical, depth;

    effect->owner = owner;
    position = owner->body.position;
    position.y += 150;
    screen = &effect->startPosition;
    world = &position;
    x = world->x;
    z = world->z;
    screen->x = DamageNumber_ProjectScale(3 * (x - z));
    scaledSum = DamageNumber_ProjectScale(3 * (x + z));
    sum = scaledSum;
    vertical = DamageNumber_ProjectScale(3 * world->y);
    screen->y = sum - vertical;
    depth = sum + vertical;
    screen->x = screen->x - gCameraOrigin[0] + 120;
    screen->y = screen->y - gCameraOrigin[1] + 80;
    screen->z = depth - gCameraOrigin[2];
    HealthRestoreEffect_InitAnimation(effect);
    HealthRestoreEffect_InitParticlePool(effect);
    effect->state = HealthRestoreEffect_UpdateIconArc;
    effect->timer = 0;
    gEngineFlags |= 1;
    return 0;
}
