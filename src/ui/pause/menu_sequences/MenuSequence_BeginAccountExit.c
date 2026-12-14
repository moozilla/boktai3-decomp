#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"

void PauseMenu_HideAllSprites(void *);
void Anim_SetKeyframes(void *, void *, u32, u32, u32);
s32 MessageWindow_ShowMessage(s32);
void MenuSequence_CallCompletionScript(struct SceneHudState *);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));
void Sound_PlaySong(u32);

void MenuSequence_BeginAccountExit(struct SceneHudState *p)
{
    PauseMenu_HideAllSprites(p);
    p->accountAnimation.flags &= ~1;
    p->accountAnimation.position.x = -28;
    p->accountAnimation.position.y = 32;
    Anim_SetKeyframes(&p->accountAnimation, &p->accountResource, 6, 2, 0);
    p->accountChoices[0].flags &= ~1;
    if (p->actionOwner->actionMode != PLAYER_MODE_SABATA)
        p->accountChoices[1].flags &= ~1;
    p->accountCursor.flags &= ~1;
    Sound_PlaySong(0x2C1);
    MessageWindow_ShowMessage(3);
    Hud_SetUpdateCallback(p, MenuSequence_CallCompletionScript);
}
