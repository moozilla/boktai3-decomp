#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/ram.h"
void SceneActors_Destroy(void *);
void Vanargand_DestroyHeadSprite(struct VanargandHeadSprite *);
void Vanargand_DestroyArc(struct PositionedArc *);
void Vanargand_RemovePartSprites(void *);
void VanargandProjectilePool_BeginIdleExpiry(void *);
void Task_Kill(void *);
void Vanargand_Destroy(struct VanargandPairAttack *p)
{
    SceneActors_Destroy(p);
    Vanargand_DestroyHeadSprite(&p->head);
    Vanargand_DestroyArc(&p->arc);
    Vanargand_RemovePartSprites(&p->part);
    VanargandProjectilePool_BeginIdleExpiry(p->projectilePool);
    Task_Kill(p->afterimages);
    gSceneComposite = 0;
}
