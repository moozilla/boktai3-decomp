#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_NextRowLow(struct VanargandPairAttack *boss)
{
    s32 count;
    s32 t;
    switch (boss->attackRow) {
        case 3:
            count = ScenePair_CountPositiveCounters(boss->pair);
            if (count == 2)
                boss->attackRow = 4;
            else if (count == 0)
                boss->attackRow = 6;
            break;
        case 4:
            if (ScenePair_CountPositiveCounters(boss->pair) != 2) {
                boss->attackRow = 3;
                break;
            }
            t = boss->base.healthRatio;
            if (t <= 42)
                boss->attackRow = 8;
            else
                boss->attackRow = 7;
            break;
        case 6:
            if (ScenePair_CountPositiveCounters(boss->pair)) {
                boss->attackRow = 3;
                break;
            }
            boss->attackRow = 12;
            break;
        case 7:
        case 8:
            if (ScenePair_CountPositiveCounters(boss->pair) != 2) {
                boss->attackRow = 3;
                break;
            }
            boss->attackRow = 5;
            break;
        case 11:
            boss->attackRow = 6;
            break;
        case 5:
        case 9:
        case 10:
        case 12:
        default:
            boss->attackRow = 3;
            break;
    }
}
