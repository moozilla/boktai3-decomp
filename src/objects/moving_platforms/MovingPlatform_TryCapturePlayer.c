#include "objects/moving_platforms/named_object.h"
#include "player/player.h"
#include "engine/engine.h"
#include "objects/moving_platforms/named_object_flags.h"
#include "scene/motion/scene_actor_terrain.h"

extern const struct ContactPosition gMovingPlatformContactBounds;

s32 Player_TestAttachmentFlags(struct Player *, u32);
void Player_SetPendingObject(struct Player *, void *);
u8 MovingPlatform_IsMapCellOccupied(s32);

void MovingPlatform_TryCapturePlayer(struct NamedObject *object)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        if (gPlayers[i] && Player_TestAttachmentFlags(gPlayers[i], 1) &&
            NamedObjectFlags_Has(8, &object->flags)) {
            s32 cell = SceneActorTerrain_GetCellIndex(
                (const struct ContactPosition *)&gPlayers[i]->position);

            if (!MovingPlatform_IsMapCellOccupied(cell)) {
                u16 attr = ((u16 *)SceneActorTerrain_GetCell(cell))[1];

                if (attr & 0x80) {
                    struct ContactPosition delta;

                    SceneActorTerrain_Subtract(
                        &delta, (const struct ContactPosition *)&gPlayers[i]->position,
                        &object->body.position);
                    if (delta.x > gMovingPlatformContactBounds.x || delta.x < -gMovingPlatformContactBounds.x ||
                        delta.y > gMovingPlatformContactBounds.y || delta.y < -gMovingPlatformContactBounds.y ||
                        delta.z > gMovingPlatformContactBounds.z || delta.z < -gMovingPlatformContactBounds.z) {
                        Player_SetPendingObject(gPlayers[i], &object->body.position);
                        MovingPlatform_EnableFlags(0x100, object);
                    }
                }
            }
        }
    }
}
