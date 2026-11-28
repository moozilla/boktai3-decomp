#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"

void PauseMenu_HideAllSprites(void *);
void Anim_SetKeyframes(void *, void *, u32, u32, u32);
void Sound_PlaySong(u32);
s32 MessageWindow_ShowMessage(s32);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));
void MenuSequence_SlideAnimationLeft(struct SceneHudState *);

void MenuSequence_BeginAnimation6(struct SceneHudState *p)
{
    PauseMenu_HideAllSprites(p);
    p->accountAnimation.flags &= ~1;
    p->accountAnimation.position.x = -28;
    p->accountAnimation.position.y = 32;
    Anim_SetKeyframes(&p->accountAnimation, &p->accountResource, 6, 2, 0);
    Sound_PlaySong(0x2C1);
    MessageWindow_ShowMessage(3);
    Hud_SetUpdateCallback(p, MenuSequence_SlideAnimationLeft);
}
