#include "effects/screen/presentation_sequence.h"
// Provisional name: Presentation_Initialize
s32 Script_SeekToKeyword(s32);
s32 Script_GetValue(void);
void Presentation_InitializeBackground(void *);
void Presentation_InitializeSprites(void *);
void Presentation_ConfigureLayout(void *);
void Presentation_ConfigureFrameRange(void *);
s32 ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);
// Parse sequence options and initialize its scripted presentation components.
s32 Presentation_Initialize(struct PresentationSequence *p)
{
    s32 found;
    if (Script_SeekToKeyword('i'))
        p->option = Script_GetValue();
    else
        p->option = 0;
    if (Script_SeekToKeyword('p'))
        p->handle = (void *)Script_GetValue();
    else
        p->handle = NULL;
    Presentation_InitializeBackground(p);
    Presentation_InitializeSprites(p);
    Presentation_ConfigureLayout(p);
    Presentation_ConfigureFrameRange(p);
    return ScreenTransition_SendCommand(0, 4, 4, 4, 4, 0xffff, 0);
}
