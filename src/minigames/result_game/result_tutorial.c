#include "engine/engine_pause_flags.h"
#include "minigames/result_game/result_tutorial.h"
#include "script/script_utility.h"

void Blend_SetAlpha(int, int, int);
void MessageWindow_ShowMessage(int);
void ResultGame_ShowTargetMarker(void *);
void ResultGame_HideTargetMarker(void *);
void ResultGame_SetPressVisibility(void *);
void ResultGame_ScoreAlignment(void *);
void ResultGame_ScorePress(void *);
void ResultGame_ShowPressMarker(void *);
void ScreenTransition_SendCommand(int, int, int, int, int, int, int);
void Sound_PauseChannel10(int);
void ScrollingDialogue_RequestHide(void);
int ResultMenu_ConfigureLayers(int, int);
void ResultMenu_InitializeLayer(void);
void MessageWindow_SetMessageTable(void *);
void MessageWindow_SetBounds(int, int, int, int);
void MessageWindow_SetPalette(int);
void MessageWindow_SetDisplayMode(int);
void ResultGame_InitializeDisplay(void *);
void ResultMenu_SetPhase(void *, void *);
void ResultMenu_UpdateDisplay(void *);
void *Script_GetTextSourcePc(void);
void ResultMenu_CreateGraphics(void *);
void Sound_PlayTrackedSong(int);
void ResultMenu_OnTaskExit(void *);
int ResultTutorial_FadeIn(struct ResultMenu *tutorial)
{
    int fade;
    if (tutorial->alpha == 16)
        return 1;
    fade = tutorial->timer >> 1;
    Blend_SetAlpha(0, 8 - fade, fade + 8);
    tutorial->alpha = fade + 8;
    ++tutorial->timer;
    return 0;
}

int ResultTutorial_FadeOut(struct ResultMenu *tutorial)
{
    int fade, alpha;
    if (tutorial->alpha == 8)
        return 1;
    fade = tutorial->timer >> 1;
    alpha = 16 - fade;
    Blend_SetAlpha(0, fade, alpha);
    tutorial->alpha = alpha;
    ++tutorial->timer;
    return 0;
}

int ResultTutorial_ShowPrompt(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            MessageWindow_ShowMessage(tutorial->prompt);
            ++tutorial->phase;
            tutorial->timer = 0;
        case 1:
            if (ResultTutorial_FadeIn(tutorial)) {
                AnimSprite_Show(&tutorial->widgets[14]);
                return 1;
            }
            break;
    }
    return 0;
}

int ResultTutorial_HidePrompt(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            AnimSprite_Hide(&tutorial->widgets[14]);
        case 1:
            if (ResultTutorial_FadeOut(tutorial))
                return 1;
            break;
    }
    return 0;
}

int ResultTutorial_SlideMarkerIn(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            ResultGame_ShowTargetMarker(tutorial);
            tutorial->playerPosition = 0;
            tutorial->targetPosition = 0;
            ++tutorial->phase;
            tutorial->timer = 0;
            break;
        case 1:
            tutorial->playerPosition += 176;
            tutorial->targetPosition = tutorial->playerPosition;
            if (tutorial->playerPosition > 3584) {
                tutorial->playerPosition = 3584;
                return 1;
            }
            break;
    }
    return 0;
}

int ResultTutorial_BlinkPlayer(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            break;
        case 1: {
            int frame = tutorial->timer & 31;
            int visible;
            if (frame == 0)
                Sound_PlaySong(0x2b0);
            if (frame <= 19)
                visible = 1;
            else if (frame <= 29)
                visible = 0;
            else
                visible = 1;
            if (visible)
                AnimSprite_Show(&tutorial->widgets[4]);
            else
                AnimSprite_Hide(&tutorial->widgets[4]);
            if ((tutorial->timer >> 5) > 2)
                return 1;
            ++tutorial->timer;
            break;
        }
    }
    return 0;
}

int ResultTutorial_BlinkTarget(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            break;
        case 1: {
            int frame = tutorial->timer & 31;
            int visible;
            if (frame == 0)
                Sound_PlaySong(0x2b0);
            if (frame <= 19)
                visible = 1;
            else if (frame <= 29)
                visible = 0;
            else
                visible = 1;
            if (visible)
                ResultGame_ShowTargetMarker(tutorial);
            else
                ResultGame_HideTargetMarker(tutorial);
            if ((tutorial->timer >> 5) > 2)
                return 1;
            ++tutorial->timer;
            break;
        }
    }
    return 0;
}

extern int gResultGamePlayerVelocityByLevel[];

extern u8 gResultGameAccelerationDelayByLevel[], gResultGameDecelerationByLevel[];

int ResultTutorial_MovePlayer(struct ResultMenu *tutorial, int input)
{
    if (input) {
        tutorial->playerVelocity = gResultGamePlayerVelocityByLevel[4];
    } else if (tutorial->playerVelocity > 0) {
        tutorial->playerVelocity = 0;
        tutorial->accelerationDelay = 0;
    } else if (tutorial->accelerationDelay < gResultGameAccelerationDelayByLevel[4]) {
        tutorial->playerVelocity = 0;
        ++tutorial->accelerationDelay;
    } else {
        tutorial->playerVelocity -= gResultGameDecelerationByLevel[4];
        if (tutorial->playerVelocity < -22)
            tutorial->playerVelocity = -22;
    }
    tutorial->playerPosition += tutorial->playerVelocity;
}

int ResultTutorial_DemonstrateMovement(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase++;
            tutorial->timer = 0;
            break;
        case 1:
        case 3:
        case 5:
            tutorial->timer++;
            if ((tutorial->timer & 3) == 0) {
                ResultTutorial_MovePlayer(tutorial, 1);
            } else {
                ResultTutorial_MovePlayer(tutorial, 0);
            }
            if (tutorial->playerPosition > 0x1000) {
                tutorial->phase++;
            }
            break;
        case 2:
        case 4:
        case 6:
            ResultTutorial_MovePlayer(tutorial, 0);
            if (tutorial->playerPosition <= 0xBFF) {
                tutorial->phase++;
                if (tutorial->phase > 5)
                    return 1;
            }
            break;
        default:
            break;
    }
    return 0;
}

int ResultTutorial_RaiseMarker(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
        case 1:
            if ((++tutorial->timer & 3) == 0)
                ResultTutorial_MovePlayer(tutorial, 1);
            else
                ResultTutorial_MovePlayer(tutorial, 0);
            if (tutorial->playerPosition > 4096)
                return 1;
            break;
    }
    return 0;
}

int ResultTutorial_LowerMarker(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            break;
        case 1:
            ResultTutorial_MovePlayer(tutorial, 0);
            if (tutorial->playerPosition <= 3071)
                return 1;
            break;
    }
    return 0;
}

extern u8 gResultGameTargetSpeedByDifficulty[];

int ResultTutorial_DemonstrateTracking(struct ResultMenu *tutorial)
{
    int speed = gResultGameTargetSpeedByDifficulty[tutorial->difficulty];
    switch (tutorial->phase) {
        case 0:
            ++tutorial->phase;
            tutorial->elapsed = 0;
            tutorial->timer = 0;
            break;
        case 1:
        case 5:
        case 9:
            tutorial->targetPosition += speed;
            if (tutorial->targetPosition > 4096) {
                ++tutorial->phase;
                tutorial->timer = 0;
            }
            break;
        case 2:
        case 6:
        case 10:
            if (++tutorial->timer > 30)
                ++tutorial->phase;
            break;
        case 3:
        case 7:
        case 11:
            tutorial->targetPosition -= speed;
            if (tutorial->targetPosition <= 3071) {
                ++tutorial->phase;
                tutorial->timer = 0;
            }
            break;
        case 4:
        case 8:
        case 12:
            if (++tutorial->timer > 10) {
                if (++tutorial->phase > 11)
                    return 1;
            }
            break;
    }
    if (tutorial->playerPosition < tutorial->targetPosition - 96)
        ResultTutorial_MovePlayer(tutorial, 1);
    else
        ResultTutorial_MovePlayer(tutorial, 0);
    if ((tutorial->elapsed & 15) == 0)
        ResultGame_ScoreAlignment(tutorial);
    ++tutorial->elapsed;
    return 0;
}

int ResultTutorial_SlideMarkerOut(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            ResultGame_HideTargetMarker(tutorial);
            break;
        case 1:
            tutorial->playerPosition -= 176;
            if (tutorial->playerPosition <= 0) {
                tutorial->playerPosition = 0;
                return 1;
            }
            break;
    }
    return 0;
}

int ResultTutorial_InitializePressDemo(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            ResultGame_ShowTargetMarker(tutorial);
            ResultGame_SetPressVisibility(tutorial);
            tutorial->pressState = 255;
            tutorial->pressed = 0;
            tutorial->playerPosition = 0;
            tutorial->targetPosition = 1536;
            ++tutorial->phase;
            tutorial->timer = 0;
            break;
        case 1:
            tutorial->playerPosition += 1024;
            if (tutorial->playerPosition > 3584) {
                tutorial->playerPosition = 3584;
                return 1;
            }
            break;
    }
    return 0;
}

int ResultTutorial_BlinkPressMarker(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            break;
        case 1: {
            int frame = tutorial->timer & 31;
            int visible;
            if (frame == 0)
                Sound_PlaySong(0x2b0);
            if (frame <= 19)
                visible = 1;
            else if (frame <= 29)
                visible = 0;
            else
                visible = 1;
            if (visible)
                AnimSprite_Show(&tutorial->widgets[4]);
            else
                AnimSprite_Hide(&tutorial->widgets[4]);
            if ((tutorial->timer >> 5) > 2)
                return 1;
            ++tutorial->timer;
            break;
        }
    }
    return 0;
}

void ResultTutorial_Press(struct ResultMenu *tutorial, int pressed)
{
    if ((s8)tutorial->pressState == 0 && pressed) {
        tutorial->pressState = 1;
        tutorial->pressed = 1;
        ResultGame_ScorePress(tutorial);
        tutorial->pressScore = tutorial->lastPressScore;
        ResultGame_ShowPressMarker(tutorial);
    }
}

extern int gResultGamePressStepByLevel[];

extern u8 gResultGameTargetWidthByDifficulty[];

int ResultTutorial_DemonstrateEarlyPress(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->pressState = 255;
            tutorial->pressed = 0;
            tutorial->timer = 0;
            break;
        case 1:
            tutorial->playerPosition += 1024;
            tutorial->pressState = 255;
            if (tutorial->playerPosition > 5631) {
                tutorial->pressState = 0;
                tutorial->playerPosition = 5632;
                ++tutorial->phase;
            }
            break;
        case 2: {
            int width;
            tutorial->playerPosition -= gResultGamePressStepByLevel[4];
            width = gResultGameTargetWidthByDifficulty[tutorial->difficulty] << 5;
            if (tutorial->playerPosition - tutorial->targetPosition < width + 512)
                ResultTutorial_Press(tutorial, 1);
            if (tutorial->playerPosition <= 0) {
                tutorial->playerPosition = 0;
                return 1;
            }
            break;
        }
    }
    return 0;
}

int ResultTutorial_DemonstrateLatePress(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->pressState = 255;
            tutorial->pressed = 0;
            tutorial->timer = 0;
            break;
        case 1:
            tutorial->playerPosition += 1024;
            tutorial->pressState = 255;
            if (tutorial->playerPosition > 5631) {
                tutorial->playerPosition = 5632;
                tutorial->pressState = 0;
                ++tutorial->phase;
            }
            break;
        case 2: {
            int width;
            tutorial->playerPosition -= gResultGamePressStepByLevel[4];
            width = gResultGameTargetWidthByDifficulty[tutorial->difficulty] << 5;
            if (tutorial->playerPosition - tutorial->targetPosition < width - 256)
                ResultTutorial_Press(tutorial, 1);
            if (tutorial->playerPosition <= 0) {
                tutorial->playerPosition = 0;
                return 1;
            }
            break;
        }
    }
    return 0;
}

int ResultTutorial_DemonstrateAccuratePress(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->pressState = 255;
            tutorial->pressed = 0;
            tutorial->timer = 0;
            break;

        case 1:
            tutorial->playerPosition += 1024;
            tutorial->pressState = 255;
            if ((tutorial->playerPosition) > 5631) {
                tutorial->playerPosition = 5632;
                tutorial->pressState = 0;
                ++tutorial->phase;
            }
            break;

        case 2:
            tutorial->playerPosition -= gResultGamePressStepByLevel[4];
            if (tutorial->playerPosition - tutorial->targetPosition <= 95)
                ResultTutorial_Press(tutorial, 1);
            if (tutorial->playerPosition <= 0) {
                tutorial->playerPosition = 0;
                return 1;
            }
            break;
    }
    return 0;
}

int ResultTutorial_BlinkScore(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            break;
        case 1: {
            u32 *flags = &tutorial->markers[0].flags;
            int frame = tutorial->timer & 31;
            int visible;
            if (frame == 0)
                Sound_PlaySong(0x2b0);
            if (frame <= 19)
                visible = 1;
            else if (frame <= 29)
                visible = 0;
            else
                visible = 1;
            if (visible)
                *flags &= ~1;
            else
                *flags |= 1;
            if ((tutorial->timer >> 5) > 2) {
                *flags |= 1;
                return 1;
            }
            ++tutorial->timer;
            break;
        }
    }
    return 0;
}

int ResultTutorial_BlinkTimer(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            break;
        case 1: {
            int frame = tutorial->timer & 31;
            int visible;
            if (frame == 0)
                Sound_PlaySong(0x2b0);
            if (frame <= 19)
                visible = 1;
            else if (frame <= 29)
                visible = 0;
            else
                visible = 1;
            if (visible)
                tutorial->hideTimer = 0;
            else
                tutorial->hideTimer = 1;
            if ((tutorial->timer >> 5) > 2)
                return 1;
            ++tutorial->timer;
            break;
        }
    }
    return 0;
}

int ResultTutorial_BlinkLevel(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            break;
        case 1: {
            int frame = tutorial->timer & 31;
            int visible;
            if (frame == 0)
                Sound_PlaySong(0x2b0);
            if (frame <= 19)
                visible = 1;
            else if (frame <= 29)
                visible = 0;
            else
                visible = 1;
            if (visible)
                tutorial->hideLevel = 0;
            else
                tutorial->hideLevel = 1;
            if ((tutorial->timer >> 5) > 2)
                return 1;
            ++tutorial->timer;
            break;
        }
    }
    return 0;
}

int ResultTutorial_AnimateLevel(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->phase = 1;
            tutorial->timer = 0;
            break;
        case 1:
            tutorial->level = (tutorial->timer >> 4) + 3;
            if (++tutorial->timer > 94) {
                ++tutorial->phase;
                tutorial->timer = 0;
            }
            break;
        case 2:
            tutorial->level = 8 - (tutorial->timer >> 4);
            if (++tutorial->timer > 78)
                return 1;
            break;
    }
    return 0;
}

int ResultTutorial_Close(struct ResultMenu *tutorial)
{
    int value;
    struct ScriptUtilityArguments args;
    switch (tutorial->phase) {
        case 0:
            ScreenTransition_SendCommand(3, 4, 4, 4, 4, 0xffff, 0);
            Sound_PauseChannel10(5);
            ++tutorial->phase;
            tutorial->timer = 0;
            break;
        case 1:
            if (++tutorial->timer > 31) {
                args.count = 0;
                args.values = &value;
                if (tutorial->completionScript)
                    Script_Call(tutorial->completionScript, &args);
                Engine_ClearPauseFlags(4);
                ScrollingDialogue_RequestHide();
                Task_Kill(tutorial);
                return 1;
            }
            break;
    }
    return 0;
}

void ResultTutorial_Open(struct ResultMenu *tutorial)
{
    switch (tutorial->phase) {
        case 0:
            tutorial->layer = ResultMenu_ConfigureLayers(14, 1);
            ResultMenu_InitializeLayer();
            MessageWindow_SetMessageTable(tutorial->messageTable);
            MessageWindow_SetBounds(1, 1, 30, 6);
            MessageWindow_SetPalette(0x81b);
            MessageWindow_SetDisplayMode(1);
            ResultGame_InitializeDisplay(tutorial);
            MessageWindow_ShowMessage(tutorial->prompt);
            ScreenTransition_SendCommand(0, 5, 4, 4, 4, 0xffff, 0);
            ++tutorial->phase;
            tutorial->timer = 0;
            break;
        case 1:
            if (++tutorial->timer > 31) {
                AnimSprite_Show(&tutorial->widgets[14]);
                tutorial->alpha = 16;
                ResultMenu_SetPhase(tutorial, ResultTutorial_UpdateSequence);
            }
            break;
    }
}

static const struct ResultTutorialStep sResultTutorialSteps[] = {
    {-1, 1, 0, NULL},
    {1, 1, 0, NULL},
    {2, 1, 1, ResultTutorial_SlideMarkerIn},
    {-1, 0, 0, ResultTutorial_BlinkPlayer},
    {3, 1, 1, ResultTutorial_BlinkTarget},
    {4, 1, 1, ResultTutorial_DemonstrateMovement},
    {5, 1, 1, ResultTutorial_RaiseMarker},
    {6, 1, 1, ResultTutorial_LowerMarker},
    {7, 1, 1, ResultTutorial_DemonstrateTracking},
    {8, 1, 1, ResultTutorial_SlideMarkerOut},
    {9, 1, 1, ResultTutorial_InitializePressDemo},
    {-1, 0, 0, ResultTutorial_BlinkPressMarker},
    {10, 1, 1, ResultTutorial_DemonstrateLatePress},
    {-1, 0, 0, ResultTutorial_DemonstrateEarlyPress},
    {11, 1, 1, ResultTutorial_BlinkScore},
    {12, 1, 1, ResultTutorial_DemonstrateAccuratePress},
    {-1, 0, 0, ResultTutorial_DemonstrateAccuratePress},
    {-1, 0, 0, ResultTutorial_DemonstrateAccuratePress},
    {13, 1, 1, ResultTutorial_BlinkTimer},
    {14, 1, 0, NULL},
    {15, 1, 1, ResultTutorial_BlinkLevel},
    {16, 1, 1, ResultTutorial_AnimateLevel},
    {-1, 0, 0, ResultTutorial_Close}};

void ResultTutorial_UpdateSequence(struct ResultMenu *tutorial)
{
    int index = tutorial->step >> 2;
    switch (tutorial->step & 3) {
        case 0:
            if (sResultTutorialSteps[index].prompt >= 0) {
                tutorial->prompt = sResultTutorialSteps[index].prompt;
                if (ResultTutorial_ShowPrompt(tutorial)) {
                    ++tutorial->step;
                    tutorial->phase = 0;
                }
                break;
            }
            ++tutorial->step;
            tutorial->phase = 0;
        case 1:
            if (sResultTutorialSteps[index].wait) {
                if (gPadState[1] & 1) {
                    ++tutorial->step;
                    Sound_PlaySong(0x107);
                }
                break;
            }
            ++tutorial->step;
            tutorial->phase = 0;
        case 2:
            if (sResultTutorialSteps[index].hide) {
                if (ResultTutorial_HidePrompt(tutorial)) {
                    ++tutorial->step;
                    tutorial->phase = 0;
                }
                break;
            }
            ++tutorial->step;
            tutorial->phase = 0;
        case 3:
            if (sResultTutorialSteps[index].run) {
                if (sResultTutorialSteps[index].run(tutorial)) {
                    ++tutorial->step;
                    tutorial->phase = 0;
                    Sound_StopSong(0x3ed);
                    Sound_StopSong(0x3ee);
                }
                --tutorial->countdown;
            } else {
                ++tutorial->step;
                tutorial->phase = 0;
            }
            break;
    }
    ResultMenu_UpdateDisplay(tutorial);
}

u32 ResultTutorial_Finish(struct ResultMenu *tutorial)
{
    Callback_InvokeActor(tutorial, tutorial->update);
    ResultMenu_UpdateDisplay(tutorial);
    return 0;
}

int ResultTutorial_ReadScript(struct ResultMenu *tutorial)
{
    tutorial->completionScript = Script_GetKeywordValue(0x65, 0);
    if (!Script_SeekToKeyword(0x6b) || !(tutorial->messageTable = Script_GetTextSourcePc()))
        return -1;
    return 0;
}

int ResultTutorial_Initialize(struct ResultMenu *tutorial, void *owner, void *unused)
{
    struct AnimSpriteResource *r;
    tutorial->owner = owner;
    r = ScriptProc_Start(0xcb05, 0x530d);
    if (!r) {
        return -1;
    }
    tutorial->primaryResource = *r;
    ResourceHeader_Relocate(&tutorial->primaryResource, r);
    r = ScriptProc_Start(0xcb05, 0x5d04);
    if (!r) {
        return -1;
    }
    tutorial->secondaryResource = *r;
    ResourceHeader_Relocate(&tutorial->secondaryResource, r);
    if (ResultTutorial_ReadScript(tutorial) < 0) {
        return -1;
    }
    tutorial->difficulty = 4;
    tutorial->step = 0;
    tutorial->prompt = 0;
    tutorial->level = 3;
    ResultMenu_CreateGraphics(tutorial);
    ResultMenu_SetPhase(tutorial, ResultTutorial_Open);
    Sound_PlayTrackedSong(0xaa);
    gEnginePauseFlags |= (1 << 2);
    return 0;
}

void *ResultTutorial_CreateTask(void *a, void *b)
{
    struct ResultMenu *tutorial = Task_Create(11, sizeof(*tutorial));
    if (tutorial != 0) {
        Task_SetCallbacks(tutorial, (void (*)(void *))ResultTutorial_Finish, ResultMenu_OnTaskExit);
        if (ResultTutorial_Initialize(tutorial, a, b) < 0) {
            Task_Kill(tutorial);
            return 0;
        }
    }
    return tutorial;
}
