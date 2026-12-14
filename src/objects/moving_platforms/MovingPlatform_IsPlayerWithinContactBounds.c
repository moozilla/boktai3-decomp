#include "objects/moving_platforms/named_object.h"
#include "player/player.h"
#include "objects/moving_platforms/moving_platform_bounds.h"
static inline void Difference(struct ContactPosition *d, const struct ContactPosition *b,
                              const struct ContactPosition *a)
{
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
}
u8 MovingPlatform_IsPlayerWithinContactBounds(struct NamedObject *object)
{
    struct Player *player = gPlayers[0];
    struct ContactPosition delta;
    if (player) {
        Difference(&delta, &object->body.position, &player->body.position);
        if (delta.x <= gMovingPlatformContactBounds.x &&
            delta.x >= -gMovingPlatformContactBounds.x &&
            delta.y <= gMovingPlatformContactBounds.y &&
            delta.y >= -gMovingPlatformContactBounds.y &&
            delta.z <= gMovingPlatformContactBounds.z && delta.z >= -gMovingPlatformContactBounds.z)
            return 1;
    }
    return 0;
}
