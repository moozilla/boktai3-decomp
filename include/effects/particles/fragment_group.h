#ifndef GUARD_FRAGMENT_GROUP_H
#define GUARD_FRAGMENT_GROUP_H
#include "engine/video/display_animation.h"
#include "objects/scene_object.h"

/* Four groups of six ballistic fragments; resources and motion come from the spawner. */
struct FragmentGroup {
    u8 active, count, type, unknown3;
    struct SpriteRenderResource animation;
    u8 initialized[6], lifetime[6], enabled[6];
    u16 speed[6];
    struct ContactPosition velocity[6];
    struct DisplaySequenceSprite sprites[6];
};
struct FragmentManager {
    struct Task task;
    u32 frame, unknown1C;
    struct FragmentGroup groups[4];
};
void ImpactFragmentGroup_Update(struct FragmentManager *, struct FragmentGroup *);
u32 ImpactFragmentManager_Update(struct FragmentManager *);
u32 ImpactFragmentManager_Destroy(struct FragmentManager *);
s32 ImpactFragmentManager_Initialize(struct FragmentManager *, void *);
struct FragmentManager *ImpactFragmentManager_Create(void *, u32);
void AnimatedParticleManager_ClearSingleton(void);
#endif
