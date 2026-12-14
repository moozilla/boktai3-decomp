#include "bosses/sabata/sabata.h"
u32 SceneStimulus_GetTaggedPosition(struct ContactPosition *, u32);
s8 SceneStimulus_FindOverlap(u32, u32, u32, u8, u16);

/* Look for a scene stimulus within 0x400 of Sabata (bombs going off and
 * Player_EmitPositionEffect add them), passing his body id, and keep its position in
 * stimulusPosition; 1 if there is one (SABATA_OUTCOME_STIMULUS). */
s32 Sabata_FindNearbyAttackPosition(struct Sabata *sabata)
{
    s8 index = SceneStimulus_FindOverlap(sabata->base.body.position.x, sabata->base.body.position.z,
                                         0x400, 1, sabata->base.body.id);
    s32 result;
    if (index >= 0) {
        SceneStimulus_GetTaggedPosition(&sabata->stimulusPosition, index);
        result = 1;
    } else {
        result = 0;
    }
    return result;
}
