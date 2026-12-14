#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
/* Paired Vanargand actor. Field names follow observed state and sprite operations. */
void VanargandAttack_NextRowHigh(struct VanargandPairAttack *boss)
{
    s32 count;
    switch (boss->attackRow) {
        case 0:
            count = ScenePair_CountPositiveCounters(boss->pair);
            if (count == 2)
                boss->attackRow = 1;
            else if (count == 0)
                boss->attackRow = 2;
            break;
        case 2:
            count = ScenePair_CountPositiveCounters(boss->pair);
            if (count == 0)
                boss->attackRow = 12;
            else
                boss->attackRow = 0;
            break;
        case 11:
            boss->attackRow = 2;
            break;
        case 1:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 12:
        default:
            boss->attackRow = 0;
            break;
    }
}
