#include "global.h"
#include "effects/screen/presentation_sequence.h"

void Anim_Step(u8 *, u8 *);

void Presentation_UpdateLayerAnimations(struct PresentationSequence *p)
{
    Anim_Step(&p->layers[1], &p->resource);
    Anim_Step(&p->layers[2], &p->resource);
    Anim_Step(&p->layers[4], &p->resource);
    p->dropTimer++;
}
