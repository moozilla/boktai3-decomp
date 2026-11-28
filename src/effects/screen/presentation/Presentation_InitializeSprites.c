#include "effects/screen/presentation_sequence.h"
void *ScriptProc_Start(u32, u32);
void ResourceHeader_Relocate(void *, void *);
void AnimSprite_InitLinked(void *, void *, u32, u32, u32, u32, u32, void *);
void Presentation_InitializeSprites(struct PresentationSequence *p)
{
    struct ContactPosition position;
    struct AnimSpriteResource *source = ScriptProc_Start(0xCB05, 0xDF11);
    p->resource = *source;
    ResourceHeader_Relocate(&p->resource, source);
    position.x = 0;
    position.y = 0;
    position.z = 0;
    AnimSprite_InitLinked(&p->layers[0], &p->resource, 15, 0x30, 0, 0, 60, &position);
    AnimSprite_InitLinked(&p->layers[1], &p->resource, 11, 0x30, 0, 0, 60, &position);
    AnimSprite_InitLinked(&p->layers[2], &p->resource, 2, 0x30, 0, 0, 60, &position);
    AnimSprite_InitLinked(&p->layers[4], &p->resource, 5, 0x30, 0, 0, 60, &position);
    AnimSprite_InitLinked(&p->layers[3], &p->resource, 0, 0x30, 0, 0, 60, &position);
}
