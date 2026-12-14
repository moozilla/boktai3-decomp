#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

void VanargandAttack_NextRowHigh(void *);
void VanargandAttack_NextRowLow(void *);

void VanargandAttack_AdvanceRow(struct VanargandPairAttack *p)
{
    switch (p->healthLevel) {
        case 1:
            VanargandAttack_NextRowHigh(p);
            break;
        case 2:
        case 3:
            VanargandAttack_NextRowLow(p);
            break;
    }
}
