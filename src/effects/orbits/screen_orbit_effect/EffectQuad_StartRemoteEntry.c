#include "global.h"
#include "engine/video/sprite_drawable_api.h"
#include "effects/orbits/screen_orbit_effect.h"
#include "engine/ram.h"
#include "scene/collision/scene_actor_damage_visibility.h"

void EffectQuad_StartRemoteEntry(s32 player, const struct ContactPosition *position)
{
    if (gEffectQuad) {
        if (SceneActorDamage_LocalPlayer() != player) {
            struct ScreenOrbitSlot *slot =
                &((struct ScreenOrbitEffect *)gEffectQuad)->slots[player];

            slot->world = *position;
            SpriteDrawable_SelectTileFrame(
                &slot->sprite, ((struct ScreenOrbitEffect *)gEffectQuad)->resource, 0x33);
            {
                u32 entered = 1;

                slot->state = entered;
                slot->age = 0;
                slot->entered = entered;
            }
        }
    }
}
