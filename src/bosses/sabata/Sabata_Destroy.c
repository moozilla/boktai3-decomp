#include "bosses/sabata/sabata.h"
void Shadow_Destroy(void *);
void Collider_Remove(void *);
void Anim_Remove(void *);
void SpriteComponent_Destroy(void *);
void Sabata_RemoveChargeParticles(struct Sabata *);
void SceneActors_Destroy(void *);

/* Sabata's task destructor. */
s32 Sabata_Destroy(struct Sabata *sabata)
{
    Shadow_Destroy(sabata->shadow);
    Collider_Remove(&sabata->bodyCollider);
    Anim_Remove(&sabata->graphics);
    SpriteComponent_Destroy(sabata->spinEffect);
    Sabata_RemoveChargeParticles(sabata);
    SceneActors_Destroy(sabata);
    return 0;
}
