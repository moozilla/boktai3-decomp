#include "global.h"
#include "engine/video/sprite_drawable_api.h"
#include "effects/orbits/screen_orbit_effect.h"
#include "engine/ram.h"
#include "scene/collision/scene_actor_damage_visibility.h"
// Sibling of EffectQuad_StartRemoteEntry; puts a remote player's slot into state 2 (fixed slot update) with tile frame 53

void EffectQuad_StartFixedRemoteEntry(s32 player, const struct ContactPosition *position)
{
    struct ScreenOrbitSlot *slot;

    if (!gEffectQuad)
        return;
    if (SceneActorDamage_LocalPlayer() == player)
        return;
    slot = &((struct ScreenOrbitEffect *)gEffectQuad)->slots[player];
    slot->world = *position;
    SpriteDrawable_SelectTileFrame(&slot->sprite,
                                   ((struct ScreenOrbitEffect *)gEffectQuad)->resource, 53);
    {
        u8 state = 2;

        slot->state = state;
        slot->age = 0;
        slot->entered = 1;
    }
}
