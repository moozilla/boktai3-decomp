#include "monsters/centipede/centipede_body.h"
#include "monsters/scene_route_sample.h"
extern const s16 gUnk_086149C4[];
void Centipede_ApplyPendingRadialVelocity(struct TentacleBody *body)
{
    if (body->pendingImpulse != 0x7FFFFFFF) {
        struct TentacleAnimationSegment *segment = body->impulseSegment;
        u8 *anglep;
        u16 *radiusp;
        struct ContactPosition *offset;
        u32 angle;
        u32 radius;

        body->pendingImpulse = 0x7FFFFFFF;
        anglep = &segment->impulseHeading;
        radiusp = &segment->bodyCollider.responseParameter;
        offset = &segment->offset;
        angle = *anglep;
        radius = *radiusp;
        offset->x = SceneRoute_ScaleComponent(gUnk_086149C4[(angle + 0x40) & 0xFF] * radius);
        offset->y = 0;
        offset->z = SceneRoute_ScaleComponent(gUnk_086149C4[angle] * radius);
    }
}
