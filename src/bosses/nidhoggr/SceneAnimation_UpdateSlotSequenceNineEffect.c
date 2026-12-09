#include "bosses/nidhoggr/nidhoggr_animation.h"
#include "objects/scene_object_slot.h"
extern const struct Pair SceneAnimation_SequenceNineEffectOffset;
void Nidhoggr_CreateFallingAttackEffect(void *, void *, void *, void *);

void SceneAnimation_UpdateSlotSequenceNineEffect(struct Nidhoggr *boss, int i)
{
    struct Pair v;

    if (!boss->rowInitFlag[i]) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 9, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
        v = SceneAnimation_SequenceNineEffectOffset;
        Nidhoggr_CreateFallingAttackEffect(&boss->effectPool, &boss->rows[i].position, &v, boss);
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr)) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}
