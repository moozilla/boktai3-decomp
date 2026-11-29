#include "effects/projectiles/projectile_task.h"
#include "effects/bursts/explosion.h"
void SceneStimulus_AddTagged(s16, s16, s16, s16, u8, u16);

s32 Boss_FinalExplosions(struct Task4E01Projectile *projectile)
{
    struct ContactSwarmSprite *sprite = &projectile->sprite;
    struct Task4E01Params *params = &projectile->params;
    struct ContactPosition position;
    struct ContactPosition *spawn = &position;
    struct ContactPosition *origin = &sprite->position;
    position = *origin;
    spawn->y = (u16)projectile->runtime.arcStartHeight - 0x6c;
    Explosion_CreateWithCollisionFlags(&position, 1, params->damage[0], params->damage[2],
                                       params->damage[3], params->damage[1], 0x3c, params->element,
                                       0);
    spawn->x = sprite->position.x - 0x80;
    Explosion_Create(&position, 1, 0, 0, params->damage[1], 0x3c, params->element, 5);
    spawn->x = sprite->position.x + 0x80;
    Explosion_Create(&position, 1, 0, 0, params->damage[1], 0x3c, params->element, 5);
    spawn->x = sprite->position.x;
    spawn->z = sprite->position.z - 0x80;
    Explosion_Create(&position, 1, 0, 0, params->damage[1], 0x3c, params->element, 10);
    spawn->z = sprite->position.z + 0x80;
    Explosion_Create(&position, 1, 0, 0, params->damage[1], 0x3c, params->element, 10);
    SceneStimulus_AddTagged(origin->x, projectile->sprite.position.z, 0x400, 0, 1, 0xB546);
    return 2;
}
