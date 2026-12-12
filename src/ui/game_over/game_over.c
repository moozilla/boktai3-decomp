#include "engine/engine_pause.h"
#include "ui/game_over/game_over.h"
#include "engine/video/palette_pulse.h"
#include "player/player.h"
#include "ui/dialogue/message_window.h"
#include "engine/runtime.h"
#include "scene/motion/scene_actor_chase_shared.h"

void Sound_StopAllTrackedSongs(void);

void SceneLifecycle_RequestRestart(s32);

void Sprite_LinkToList(void *, s32);

void Anim_LinkToList(void *, s32);

void Sprite_InitUnlinked(void *, void *, s32);

void AnimSprite_InitCleared(void *, void *, s32, s32, s32, s32, s32, void *);

void Hud_SetMode(s32);

void ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);

void SpriteOam_QueueFlaggedProjectedSprites(void);

void Sprite_RenderFlipAwareList(void);

void sub_08219674(void);

void Video_SetRenderCallbacks(s32, void *, void *, void *);

void Player_AdvanceTetherPhase(struct Player *);

void Sound_FadeOutChannel10(s32);

static void (*sGameOverLetterHandlers[])(struct GameOver *) = {
    GameOver_InitExpansion,      GameOver_UpdateExpansion,    GameOver_UpdateLetterRebound,
    GameOver_UpdateLetterSettle, GameOver_UpdateLetterExpand, GameOver_UpdateLetterHold,
    GameOver_UpdateOpening,      GameOver_UpdateExitDelay,
};

static void (*sGameOverCloseHandlers[])(struct GameOver *) = {
    GameOver_TryBeginClose,       GameOver_FinishDelay, GameOver_UpdateCostPrompt,
    GameOver_UpdateCostSelection, GameOver_UpdateExit,
};

static inline s32 AddScaledLetterSpacing(s32 spread, struct GameOver *panel)
{
    s32 scale = panel->extentX;
    return spread + (scale >> 2);
}

void GameOver_InitExpansion(struct GameOver *panel)
{
    Sound_StopAllTrackedSongs();
    Sound_PlaySong(2);
    Sound_PlaySong(0x12c);
    panel->extentX = 10;
    panel->extentY = 0x40;
    panel->animationState = 1;
}

void GameOver_UpdateExpansion(struct GameOver *panel)
{
    panel->extentX++;
    panel->extentY += 0x1e;
    if (panel->extentY > 0x7e) {
        panel->extentY = 0x7f;
        panel->animationState = 2;
    }
}

void GameOver_UpdateLetterRebound(struct GameOver *panel)
{
    panel->extentX++;
    panel->extentY -= 3;
    if (panel->extentY <= 0x60) {
        panel->extentY = 0x60;
        panel->animationState = 3;
    }
}

void GameOver_UpdateLetterSettle(struct GameOver *panel)
{
    panel->extentX += 2;
    panel->extentY -= 3;
    if (panel->extentY <= 0x40) {
        panel->extentY = 0x40;
        panel->animationState = 4;
    }
}

void GameOver_UpdateLetterExpand(struct GameOver *panel)
{
    panel->extentX += 3;
    if (panel->extentX > 0x3f) {
        panel->extentX = 0x40;
        panel->animationState = 5;
        panel->timer = 0;
    }
}

void GameOver_UpdateLetterHold(struct GameOver *panel)
{
    panel->timer++;
    if (panel->timer > 0x13) {
        panel->animationState = 6;
        panel->timer = 0;
    }
}

void GameOver_UpdateOpening(struct GameOver *panel)
{
    panel->timer++;
    if (panel->timer == 30) {
        Sound_PlaySong(0x2F9);
    } else if (panel->timer >= 150) {
        if (panel->timer == 150)
            Sound_PlaySong(0x12D);
        panel->extentX += 5;
        panel->extentY -= 5;
        if (panel->extentX >= 128) {
            s32 i;

            panel->extentX = 1;
            panel->extentY = 1;
            for (i = 0; i < 8; i++)
                panel->sprites[i].flags |= 1;
            panel->animationState = 7;
            panel->timer = 0;
        }
    }
}

void GameOver_UpdateExitDelay(struct GameOver *panel)
{
    panel->timer++;
    if (panel->timer > 0x59)
        panel->animationState = 8;
}

void GameOver_UpdateLetterTransforms(struct GameOver *panel)
{
    s32 i;
    s32 spread;

    for (i = 0; i < 8; i++) {
        panel->sprites[i].scaleX = panel->extentX;
        panel->sprites[i].scaleY = panel->extentY;
    }
    for (i = 3, spread = 0; i >= 0; i--) {
        if (panel->extentX > 64) {
            panel->sprites[i].position.x = panel->sprites[i].baseX - spread;
            spread = AddScaledLetterSpacing(spread - 16, panel);
        } else {
            panel->sprites[i].position.x = panel->sprites[i].baseX;
        }
    }
    spread = 0;
    for (i = 4; i < 8; i++) {
        if (panel->extentX > 64) {
            panel->sprites[i].position.x = panel->sprites[i].baseX + spread;
            spread = AddScaledLetterSpacing(spread - 16, panel);
        } else {
            panel->sprites[i].position.x = panel->sprites[i].baseX;
        }
    }
}

void GameOver_StopPresentation(void)
{
    SceneActorChase_AndWordFlags(&gEngineFlags, ~0x400);
    Sound_StopSong(2);
    SceneLifecycle_RequestRestart(0);
}

void GameOver_UpdateLetterAnimation(struct GameOver *panel)
{
    sGameOverLetterHandlers[panel->animationState](panel);
    GameOver_UpdateLetterTransforms(panel);
}

void GameOver_ShowGraphics(struct GameOver *panel)
{
    s32 i;

    for (i = 0; i < 8; i++)
        Sprite_LinkToList(&panel->sprites[i], 0);
    Anim_LinkToList(&panel->overlay, 0);
    panel->graphicsLinked = 1;
}

void GameOver_InitSprites(struct GameOver *panel)
{
    s32 i;
    struct GameOverSprite *sprite;
    panel->extentX = 1;
    panel->extentY = 1;
    for (i = 0; i < 8; i++) {
        s32 x = i * 16 + 56;
        sprite = &panel->sprites[i];
        sprite->baseX = x;
        sprite->baseY = 72;
        if (i > 3)
            sprite->baseX += 16;
        AnimData_Load(sprite->animation, 0x654B);
        Sprite_InitUnlinked(sprite, sprite->animation, 0);
        sprite->priority = 0;
        sprite->flags = 0x1033;
        sprite->position.x = sprite->baseX;
        sprite->position.y = sprite->baseY;
        sprite->scaleX = panel->extentX;
        sprite->scaleY = panel->extentY;
        sprite->frame = i;
    }
}

void GameOver_InitOverlay(struct GameOver *panel)
{
    struct AnimSpriteResource *resource = ScriptProc_Start(0xCB05, 0x530D);
    if (resource) {
        struct SceneInputPackedPosition position;
        panel->overlayResource = *resource;
        ResourceHeader_Relocate(&panel->overlayResource, resource);
        position.x = -8;
        position.y = -8;
        position.z = 0;
        AnimSprite_InitCleared(&panel->overlay, &panel->overlayResource, 0x4B, 0x1091, 0, 0, 60,
                               &position);
        CpuCopy32(panel->overlay.palette, panel->overlayPalette, sizeof(panel->overlayPalette));
        panel->overlay.paletteBank = 0x3AA;
        panel->overlay.palette = panel->overlayPalette;
        panel->choice = 0;
    }
}

void GameOver_StartFromScript(void)
{
    struct GameOver *panel = gGameOver;

    if (panel) {
        GameOver_ShowGraphics(panel);
        Hud_SetMode(7);
        panel->closeState = 1;
        if (Script_SeekToKeyword('f') && Script_GetValue())
            ScreenTransition_SendCommand(3, 5, 4, 4, 4, 0x1FFF, 2);
    }
}

void GameOver_TryBeginClose(struct GameOver *panel)
{
    if (Engine_PauseBits(0x400)) {
        GameOver_ShowGraphics(panel);
        Hud_SetMode(7);
        if (gPlayers[0]->tetherMode == 0x21 || gPlayers[0]->tetherMode == 0x22)
            panel->costIndex = 1;
        else
            ScreenTransition_SendCommand(3, 5, 4, 4, 4, 0x1FFF, 2);
        panel->closeState = 1;
    }
}

void GameOver_FinishDelay(struct GameOver *panel)
{
    if (++panel->timer >= 32) {
        s32 i;

        for (i = 0; i < 8; i++)
            panel->sprites[i].flags &= ~1;
        Video_SetRenderCallbacks(0, SpriteOam_QueueFlaggedProjectedSprites,
                                 Sprite_RenderFlipAwareList, sub_08219674);
        panel->closeState = 2;
    }
}

void GameOver_UpdateCostPrompt(struct GameOver *panel)
{
    GameOver_UpdateLetterAnimation(panel);
    if (panel->animationState == 6) {
        panel->overlay.flags &= ~1;
        Hud_SetMode(3);
        MessageWindow_SetBounds(1, 13, 28, 4);
        MessageWindow_SetDisplayMode(1);
        MessageWindow_SetMessageTable(panel->text);
        MessageWindow_SetNumberArgument(0, panel->costs[panel->costIndex]);
        if (gGameState->solarBankBalance >= panel->costs[panel->costIndex])
            MessageWindow_ShowMessage(0);
        else
            MessageWindow_ShowMessage(1);
        panel->closeState = 3;
    }
}

void GameOver_UpdateCostSelection(struct GameOver *panel)
{
    s32 decision = -1;
    if (gPadState[0].pressed & A_BUTTON) {
        if (panel->choice)
            decision = 0;
        else
            decision = 1;
        Sound_PlaySong(221);
    } else if (gPadState[0].pressed & B_BUTTON) {
        decision = 0;
        Sound_PlaySong(222);
    }
    if (decision == 0) {
        panel->overlay.flags |= 1;
        MessageWindow_Clear();
        Hud_SetMode(7);
        Player_AdvanceTetherPhase(gPlayers[0]);
        Sound_FadeOutChannel10(2);
        panel->timer = 0;
        panel->choice = 1;
        panel->animationState = 6;
        panel->closeState = 4;
    } else if (decision == 1) {
        s32 i;
        Sound_FadeOutChannel10(2);
        panel->overlay.flags |= 1;
        for (i = 0; i < 8; i++)
            panel->sprites[i].flags |= 1;
        MessageWindow_Clear();
        Hud_SetMode(7);
        if (panel->procedure) {
            struct GameOverScriptArgs args;
            s32 value;
            args.count = 1;
            value = panel->costs[panel->costIndex];
            args.values = &value;
            Script_Call(panel->procedure, &args);
        }
        Task_Kill(panel);
    } else {
        u32 changed = 0;
        if (gPadState[0].pressed & DPAD_LEFT)
            changed = panel->choice != 0;
        else if ((gPadState[0].pressed & DPAD_RIGHT) && !panel->choice)
            changed = 1;
        if (changed) {
            Sound_PlaySong(220);
            panel->choice = 1 - panel->choice;
            if (panel->choice)
                Anim_LoadKeyframe(&panel->overlay, &panel->overlayResource, 76, 1);
            else
                Anim_LoadKeyframe(&panel->overlay, &panel->overlayResource, 75, 1);
        }
        Palette_UpdateHighlightPulse(&panel->overlayPalette[12], &panel->pulseFrame);
    }
}

void GameOver_UpdateExit(struct GameOver *panel)
{
    GameOver_UpdateLetterAnimation(panel);
    if (panel->animationState == 8) {
        SceneActorChase_AndWordFlags(&gEngineFlags, ~0x400);
        gPlayTimeCounterEnabled = 0;
        SceneLifecycle_RequestRestart(panel->choice);
        Task_Kill(panel);
    }
}

s32 GameOver_OnUpdate(struct GameOver *panel)
{
    sGameOverCloseHandlers[panel->closeState](panel);
    return 0;
}

u32 GameOver_OnDestroy(struct GameOver *panel)
{
    if (panel->graphicsLinked) {
        s32 i;

        for (i = 0; i < 8; i++)
            Sprite_Remove(&panel->sprites[i]);
        Anim_Remove(&panel->overlay);
    }
    gGameOver = 0;
    return 0;
}

s32 GameOver_Initialize(struct GameOver *panel)
{
    GameOver_InitSprites(panel);
    GameOver_InitOverlay(panel);
    panel->closeState = 0;
    panel->animationState = 0;
    panel->timer = 0;
    panel->graphicsLinked = 0;
    if (Script_SeekToKeyword('r'))
        panel->text = Script_GetTextSourcePc();
    if (Script_SeekToKeyword('c')) {
        panel->costs[0] = Script_GetValue();
        panel->costs[1] = Script_GetValue();
    } else {
        panel->costs[0] = 500;
        panel->costs[1] = 250;
    }
    panel->costIndex = 0;
    if (Script_SeekToKeyword('p'))
        panel->procedure = Script_GetValue();
    else
        panel->procedure = 0;
    gGameOver = panel;
    panel->pulseFrame = 0;
    return 0;
}

void *GameOver_Create(void)
{
    struct GameOver *panel;

    if (gGameOver)
        return gGameOver;
    panel = Task_Create(11, sizeof(struct GameOver));
    if (panel) {
        Task_SetCallbacks(panel, (void (*)(void *))GameOver_OnUpdate,
                          (void (*)(void *))GameOver_OnDestroy);
        if (GameOver_Initialize(panel) < 0) {
            Task_Kill(panel);
            return 0;
        }
    }
    return panel;
}
