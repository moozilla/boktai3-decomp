#include "effects/screen/presentation_sequence.h"
// Provisional name: Presentation_ConfigureLayout
void Anim_LoadKeyframe(void *, void *, s32, s32);
void Anim_SetKeyframes(void *, void *, s32, s32, s32);
void Presentation_UpdateLayerAnimations(void *);
void Presentation_ClearTilemap(void);
// Configure the presentation layers for the selected scripted sequence layout.
void Presentation_ConfigureLayout(struct PresentationSequence *p)
{
    p->layers[0].flags &= ~1;
    switch (p->option) {
        case 0:
            p->layers[0].flags |= 1;
            break;
        case 1:
            Anim_LoadKeyframe(&p->layers[0], &p->resource, 15, 1);
            break;
        case 2:
            Anim_LoadKeyframe(&p->layers[0], &p->resource, 16, 1);
            break;
        case 3:
        case 4:
            Anim_LoadKeyframe(&p->layers[0], &p->resource, 17, 1);
            break;
        case 5:
            Anim_LoadKeyframe(&p->layers[0], &p->resource, 18, 1);
            break;
        case 6:
            Anim_LoadKeyframe(&p->layers[0], &p->resource, 19, 1);
            break;
        case 7:
        case 8:
            Anim_LoadKeyframe(&p->layers[0], &p->resource, 20, 1);
            break;
        case 9:
        case 10:
        case 11:
            Anim_LoadKeyframe(&p->layers[0], &p->resource, 21, 1);
            break;
        case 12:
            Anim_LoadKeyframe(&p->layers[0], &p->resource, 22, 1);
            break;
        case 13:
            Anim_LoadKeyframe(&p->layers[0], &p->resource, 23, 1);
            break;
        default:
            p->layers[0].flags |= 1;
            break;
    }
    switch (p->option) {
        case 0:
            p->layers[1].flags &= ~1;
            Anim_SetKeyframes(&p->layers[1], &p->resource, 0, 1, 0);
            p->layers[2].flags &= ~1;
            Anim_SetKeyframes(&p->layers[2], &p->resource, 2, 1, 0);
            p->layers[4].flags &= ~1;
            Anim_SetKeyframes(&p->layers[4], &p->resource, 3, 1, 0);
            p->layers[3].flags |= 1;
            p->callback = Presentation_UpdateLayerAnimations;
            break;
        case 1:
            p->layers[1].flags &= ~1;
            Anim_SetKeyframes(&p->layers[1], &p->resource, 0, 1, 0);
            p->layers[2].flags &= ~1;
            Anim_SetKeyframes(&p->layers[2], &p->resource, 2, 1, 0);
            p->layers[4].flags &= ~1;
            Anim_SetKeyframes(&p->layers[4], &p->resource, 3, 1, 0);
            p->layers[3].flags &= ~1;
            Anim_LoadKeyframe(&p->layers[3], &p->resource, 0, 1);
            p->callback = Presentation_UpdateLayerAnimations;
            break;
        case 4:
        case 12:
            p->layers[1].flags &= ~1;
            Anim_SetKeyframes(&p->layers[1], &p->resource, 1, 1, 0);
            p->layers[2].flags &= ~1;
            Anim_SetKeyframes(&p->layers[2], &p->resource, 2, 1, 0);
            p->layers[4].flags &= ~1;
            Anim_SetKeyframes(&p->layers[4], &p->resource, 3, 1, 0);
            p->layers[3].flags |= 1;
            p->callback = Presentation_UpdateLayerAnimations;
            break;
        case 2:
        case 9:
            p->layers[1].flags &= ~1;
            Anim_SetKeyframes(&p->layers[1], &p->resource, 0, 1, 0);
            p->layers[2].flags &= ~1;
            Anim_SetKeyframes(&p->layers[2], &p->resource, 2, 1, 0);
            p->layers[4].flags &= ~1;
            Anim_SetKeyframes(&p->layers[4], &p->resource, 3, 1, 0);
            p->layers[3].flags |= 1;
            p->callback = Presentation_UpdateLayerAnimations;
            break;
        case 3:
            p->layers[1].flags &= ~1;
            Anim_SetKeyframes(&p->layers[1], &p->resource, 0, 1, 0);
            p->layers[1].position.x = 60;
            p->layers[1].position.y = -30;
            p->layers[2].flags |= 1;
            p->layers[4].flags |= 1;
            Anim_LoadKeyframe(&p->layers[3], &p->resource, 1, 1);
            p->layers[3].position.x = -65;
            p->layers[3].position.y = 40;
            p->layers[3].flags |= 1;
            p->callback = 0;
            break;
        default:
            p->layers[1].flags |= 1;
            p->layers[2].flags |= 1;
            p->layers[4].flags |= 1;
            p->layers[3].flags |= 1;
            Presentation_ClearTilemap();
            p->callback = 0;
            break;
    }
    p->timer = 0;
}
