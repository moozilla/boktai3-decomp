#include "bosses/sabata/sabata.h"
void Shadow_Destroy(void *);
void Collider_Remove(void *);
void Anim_Remove(void *);
void SpriteComponent_Destroy(void *);
void SceneActors_RemoveConvergingParticles(struct Sabata *);
void SceneActors_Destroy(void *);

/* Sabata's task destructor. */
s32 SceneActor_DestroyComponents(struct Sabata *sabata)
{
    Shadow_Destroy(sabata->shadow);
    Collider_Remove(&sabata->bodyCollider);
    Anim_Remove(&sabata->graphics);
    SpriteComponent_Destroy(sabata->spinEffect);
    SceneActors_RemoveConvergingParticles(sabata);
    SceneActors_Destroy(sabata);
    return 0;
}
