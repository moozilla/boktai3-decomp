#include "global.h"
#include "player/equipment_flags.h"
#include "player/player.h"
#include "objects/scene_object.h"
#include "system/solar/solar_level.h"
s32 Div(s32, s32);
u32 SunClock_GetPhase(void);

s32 Player_ComputeActionScale(struct Player *player, struct SceneCollider *contact)
{
    s32 scale = 64;
    if (Player_TestEquipmentFlag(player, EQUIPMENT_SPR_ATTACK))
        scale = Div(player->derivedStats[1], 10) + 64;
    if (contact) {
        if (Player_TestEquipmentFlag(player, EQUIPMENT_VERTICAL_CUT) &&
            player->animationIndex == 0x81)
            scale += 13;
        if (Player_TestEquipmentFlag(player, EQUIPMENT_THRUST) && player->animationIndex == 0x72)
            scale += 13;
        if (Player_TestEquipmentFlag(player, EQUIPMENT_TOMAHAWK_ATTACK) &&
            (contact->contactFlags & 7))
            scale += 13;
    }
    if (Player_TestEquipmentFlag(player, EQUIPMENT_SOLAR_ATTACK)) {
        s32 bonus = Solar_ReadLevel();
        if (bonus > 0)
            scale += bonus;
    }
    switch (SunClock_GetPhase()) {
        case 1:
        case 2:
        case 3:
            if (Player_TestEquipmentFlag(player, EQUIPMENT_DAY_ATTACK))
                scale += 13;
            if (Player_TestEquipmentFlag(player, EQUIPMENT_WEAK_DAY_ATTACK))
                scale -= 13;
            break;
        case 0:
        case 4:
        case 5:
            if (Player_TestEquipmentFlag(player, EQUIPMENT_NIGHT_ATTACK))
                scale += 13;
            if (Player_TestEquipmentFlag(player, EQUIPMENT_WEAK_NIGHT_ATTACK))
                scale -= 13;
            break;
    }
    if (scale < 0)
        scale = 1;
    return scale;
}
