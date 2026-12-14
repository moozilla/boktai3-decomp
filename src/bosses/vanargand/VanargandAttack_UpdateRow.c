#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"

/* Rows of three attacks, taken in turn (VanargandAttack_PickFromRow; 0 is skipped). When a row
 * is used up, VanargandAttack_NextRowHigh/NextRowLow choose the next one from the halves and
 * health; VanargandAttack_UpdateRow jumps to row 9 when the health level changes and to row 10
 * when the player has stayed close for 128 frames. */
static u8 sVanargandAttackRows[][3] = {
    { VANARGAND_ATTACK_STRIKE, VANARGAND_ATTACK_VOLLEY, VANARGAND_ATTACK_PINCER }, /* 0: high health, start */
    { VANARGAND_ATTACK_STRIKE, VANARGAND_ATTACK_PINCER, VANARGAND_ATTACK_STRIKE }, /* 1: high health, both halves up */
    { VANARGAND_ATTACK_VOLLEY, VANARGAND_ATTACK_GRAB, VANARGAND_ATTACK_VOLLEY }, /* 2: high health, no halves */
    { VANARGAND_ATTACK_STRIKE, VANARGAND_ATTACK_VOLLEY, VANARGAND_ATTACK_PINCER }, /* 3: low health, start */
    { VANARGAND_ATTACK_STRIKE, VANARGAND_ATTACK_SHOCKWAVE, VANARGAND_ATTACK_PINCER }, /* 4: low health, both halves up */
    { VANARGAND_ATTACK_VOLLEY, VANARGAND_ATTACK_SHOCKWAVE, VANARGAND_ATTACK_GRAB }, /* 5: low health, both halves up after row 7 or 8 */
    { VANARGAND_ATTACK_VOLLEY, VANARGAND_ATTACK_GRAB, VANARGAND_ATTACK_VOLLEY }, /* 6: low health, no halves */
    { VANARGAND_ATTACK_VOLLEY, VANARGAND_ATTACK_PINCER, VANARGAND_ATTACK_BEAM }, /* 7: low health, above 1/3 */
    { VANARGAND_ATTACK_VOLLEY, VANARGAND_ATTACK_SHOCKWAVE, VANARGAND_ATTACK_BEAM }, /* 8: low health, below 1/3 */
    { VANARGAND_ATTACK_BEAM, VANARGAND_ATTACK_NONE, VANARGAND_ATTACK_NONE }, /* 9: the health level changed */
    { VANARGAND_ATTACK_GRAB, VANARGAND_ATTACK_VOLLEY, VANARGAND_ATTACK_NONE }, /* 10: the player stayed close */
    { VANARGAND_ATTACK_LONG_HOLD, VANARGAND_ATTACK_NONE, VANARGAND_ATTACK_VOLLEY }, /* 11: lowered with no halves */
    { VANARGAND_ATTACK_RISE, VANARGAND_ATTACK_REGROW, VANARGAND_ATTACK_NONE }, /* 12: still no halves after row 2 or 6 */
};
s32 __divsi3(s32, s32);
void VanargandAttack_PickFromRow(void *, u8 table[][3]);

/* Choose the next attack (attackChoice) at the end of a fight phase. The health level is
 * 3 - healthRatio / 43 (healthRatio is health * 128 / maxHealth). */
s32 VanargandAttack_UpdateRow(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    s32 quotient = __divsi3(p->base.healthRatio, 43);
    if (3 - quotient != p->healthLevel) {
        p->healthLevel = 3 - quotient;
        p->attackRow = 9;
        p->attackColumn = 0;
    } else if (p->proximityTimer > 127) {
        p->attackRow = 10;
        p->attackColumn = 0;
        p->proximityTimer = 0;
    }
    if (p->lowered == 1) {
        u32 phase = q->base.actionPhase;

        if (phase == VANARGAND_FIGHT_DESCEND) {
            s32 count = ScenePair_CountPositiveCounters(p->pair);

            if (count == 0) {
                if (p->attackRow != 2 && p->attackRow != 6 && p->attackRow != 11 && p->attackRow != 12 &&
                    p->attackRow != 9) {
                    p->attackRow = 11;
                    p->attackColumn = 0;
                }
            }
        }
    }
    if (p->lowered == 0 && q->base.actionPhase == VANARGAND_FIGHT_VOLLEY)
        p->attackChoice = VANARGAND_ATTACK_REPOSITION;
    else
        VanargandAttack_PickFromRow(p, sVanargandAttackRows);
    return 1;
}
