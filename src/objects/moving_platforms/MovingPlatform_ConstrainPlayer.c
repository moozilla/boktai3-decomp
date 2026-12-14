#include "objects/moving_platforms/named_object.h"
#include "player/player.h"
#include "engine/engine.h"
#include "objects/moving_platforms/named_object_flags.h"
#include "objects/moving_platforms/moving_platform_bounds.h"
s32 Player_TestAttachmentFlags(struct Player *, u32);
void Player_SetPositionAndSave(struct Player *, struct ContactPosition *);
u8 MovingPlatform_IsMapCellOccupied(s32);
static inline void Difference(struct ContactPosition *d, const struct ContactPosition *b,
                              const struct ContactPosition *a)
{
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
}
void MovingPlatform_ConstrainPlayer(struct NamedObject *o)
{
    struct ContactPosition delta;
    s32 i;
    for (i = 0; i < 1; i++) {
        if (gPlayers[i]) {
            if (o->state != 4 && Player_TestAttachmentFlags(gPlayers[i], 1)) {
                s32 x, z, cell;
                if (!NamedObjectFlags_Has(8, &o->flags))
                    return;
                x = ((o->body.position.x >> 4) >> 2) >> 2;
                z = ((struct ContactPosition *)&o->body.position.x)->z >> 8;
                if (x < 0 || z < 0 || x >= gTerrainWidth || z >= gTerrainHeight)
                    cell = 0;
                else
                    cell = gTerrainMap->rows[z] + x;
                if (!(MovingPlatform_IsMapCellOccupied(cell) &&
                      gPlayers[i]->body.position.y == o->body.position.y)) {
                    Difference(&delta, &o->body.position, &gPlayers[i]->body.position);
                    if (delta.x > gMovingPlatformTetherBounds.x ||
                        delta.x < -gMovingPlatformTetherBounds.x ||
                        delta.y > gMovingPlatformTetherBounds.y ||
                        delta.y < -gMovingPlatformTetherBounds.y ||
                        delta.z > gMovingPlatformTetherBounds.z ||
                        delta.z < -gMovingPlatformTetherBounds.z) {
                        if (delta.x > gMovingPlatformTetherBounds.x)
                            delta.x = gMovingPlatformTetherBounds.x;
                        else if (delta.x < -gMovingPlatformTetherBounds.x)
                            delta.x = -gMovingPlatformTetherBounds.x;
                        if (delta.z > gMovingPlatformTetherBounds.z)
                            delta.z = gMovingPlatformTetherBounds.z;
                        else if (delta.z < -gMovingPlatformTetherBounds.z)
                            delta.z = -gMovingPlatformTetherBounds.z;
                        delta.x = o->body.position.x + delta.x;
                        delta.y = o->body.position.y;
                        delta.z = o->body.position.z + delta.z;
                        Player_SetPositionAndSave(gPlayers[i], &delta);
                        NamedObjectFlags_Add(0x100, &o->flags);
                    }
                }
            }
        }
    }
}
