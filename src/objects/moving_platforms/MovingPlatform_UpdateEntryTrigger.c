#include "objects/moving_platforms/named_object.h"
#include "player/player.h"
#include "engine/engine.h"
#include "objects/moving_platforms/named_object_flags.h"
#include "scene/motion/scene_actor_terrain.h"
extern const struct ContactPosition gUnk_086064B4;
extern const struct ContactPosition gUnk_086064BC;
s32 Player_TestAttachmentFlags(struct Player *, u32);
u8 MovingPlatform_IsMapCellOccupied(s32);
static inline void Difference(struct ContactPosition *d, const struct ContactPosition *b,
                              const struct ContactPosition *a)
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
                        struct ContactPosition delta;
                        Difference(&delta, &object->body.position,
                                   (const struct ContactPosition *)&gPlayers[i]->position);
                        if (object->field_E0 & 8) {
                            if (delta.x > gUnk_086064B4.x || delta.x < -gUnk_086064B4.x ||
                                delta.y > gUnk_086064B4.y || delta.y < -gUnk_086064B4.y ||
                                delta.z > gUnk_086064B4.z || delta.z < -gUnk_086064B4.z)
                                outside = 1;
                        } else {
                            if (delta.x > gUnk_086064BC.x || delta.x < -gUnk_086064BC.x ||
                                delta.y > gUnk_086064BC.y || delta.y < -gUnk_086064BC.y ||
                                delta.z > gUnk_086064BC.z || delta.z < -gUnk_086064BC.z)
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
