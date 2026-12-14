#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
void VanargandAttack_AdvanceRow(struct VanargandPairAttack *);
void VanargandAttack_PickFromRow(struct VanargandPairAttack *boss, const u8 table[][3])
{
    do {
        boss->attackChoice = table[boss->attackRow][boss->attackColumn];
        boss->attackColumn++;
    } while (boss->attackChoice == 0 && boss->attackColumn <= 2);
    if (boss->attackColumn > 2) {
        boss->attackColumn = 0;
        VanargandAttack_AdvanceRow(boss);
        if (boss->attackChoice == 0)
            boss->attackChoice = table[boss->attackRow][boss->attackColumn];
    }
}
