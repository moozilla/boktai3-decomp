#include "objects/moving_platforms/named_object.h"
#include "player/player.h"
#include "engine/engine.h"
#include "objects/moving_platforms/named_object_flags.h"
#include "scene/motion/scene_actor_terrain.h"
#include "objects/moving_platforms/moving_platform_bounds.h"

struct SceneVec gMovingPlatformContactBounds = {128, 32, 128};
struct SceneVec gMovingPlatformAttachBounds = {128, 32, 128};

s32 Player_TestAttachmentFlags(struct Player *, u32);
u8 MovingPlatform_IsMapCellOccupied(s32);
static inline void Difference(struct SceneVec *d, const struct ContactPosition *b,
                              const struct SceneVec *a)
{
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
}
void MovingPlatform_UpdateEntryTrigger(struct NamedObject *object)
{
    s32 i;
    for (i = 0; i < 1; i++) {
        u32 outside = 0;
        if (gPlayers[i]) {
            if (!Player_TestAttachmentFlags(gPlayers[i], 1) &&
                !Player_TestAttachmentFlags(gPlayers[i], 2))
                return;
            if (NamedObjectFlags_Has(8, &object->flags)) {
                s32 cell = SceneActorTerrain_GetCellIndex(
                    (const struct ContactPosition *)&gPlayers[i]->position);
                u16 attr = ((u16 *)SceneActorTerrain_GetCell(cell))[1];
                if (attr & 0x40) {
                    if (!MovingPlatform_IsMapCellOccupied(cell)) {
                        struct SceneVec delta;
                        Difference(&delta, &object->body.position, &gPlayers[i]->position);
                        if (object->field_E0 & 8) {
                            if (delta.x > gMovingPlatformContactBounds.x || delta.x < -gMovingPlatformContactBounds.x ||
                                delta.y > gMovingPlatformContactBounds.y || delta.y < -gMovingPlatformContactBounds.y ||
                                delta.z > gMovingPlatformContactBounds.z || delta.z < -gMovingPlatformContactBounds.z)
                                outside = 1;
                        } else {
                            if (delta.x > gMovingPlatformAttachBounds.x || delta.x < -gMovingPlatformAttachBounds.x ||
                                delta.y > gMovingPlatformAttachBounds.y || delta.y < -gMovingPlatformAttachBounds.y ||
                                delta.z > gMovingPlatformAttachBounds.z || delta.z < -gMovingPlatformAttachBounds.z)
                                outside = 1;
                        }
                        if (outside) {
                            if (object->enterScript)
                                Script_Call(object->enterScript, 0);
                        }
                    }
                }
            }
        }
    }
}
