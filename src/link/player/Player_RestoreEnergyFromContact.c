#include "global.h"
#include "player/player.h"
// Restores 5 percent of the amount to current stat B (energy) clamped to max and shows the number

s32 Div(s32, s32);
void DamageNumberDisplay_Show(void *, int, int, void *, void *, int);

void Player_RestoreEnergyFromContact(struct Player *p, s32 amount)
{
    if (p->kind == PLAYER_KIND_CONTROLLED) {
        s32 heal = Div(amount * 5, 100);
        if (heal <= 0)
            heal = 1;
        if (p->energy + heal > p->maxEnergy) {
            heal = p->maxEnergy - p->energy;
            p->energy = p->maxEnergy;
        } else {
            p->energy += heal;
        }
        if (heal > 0)
            DamageNumberDisplay_Show(&p->collider, heal, 1, &p->body.position,
                                     &p->movementRequestTarget, p->unkAF0);
    }
}
