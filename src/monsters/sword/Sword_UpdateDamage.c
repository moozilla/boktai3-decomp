#include "system/game_state/enemy_defeats.h"
#include "monsters/ivy/phase_object.h"
#include "monsters/sword/sword_task.h"

void Sword_UpdateBodyPaletteRestore(void *);
void ChildGroup_ShowDamageNumber(void *, u32, u32);
void Sword_UpdateDefeatBurst(void);

void Sword_UpdateDamage(struct SwordTask *sword)
{
    if (sword->body.responseValue)
        sword->body.responseValue--;
    Sword_UpdateBodyPaletteRestore(sword);
    if (sword->damageKind) {
        sword->health -= sword->damage;
        if (sword->health < 0) {
            sword->damage += sword->health;
            sword->health = 0;
        }
        ChildGroup_ShowDamageNumber(sword, sword->damageKind, 0);
        sword->damageKind = 0;
        sword->damage = 0;
        if (sword->health <= 0) {
            PhaseObject_EnterMode((void *)sword, 1, 6);
            sword->update = Sword_UpdateDefeatBurst;
            EnemyDefeats_RecordTotals();
            EnemyDefeats_RecordType(sword->body.reactionFlags, &gGameState->defeats.sword);
        }
    }
}
