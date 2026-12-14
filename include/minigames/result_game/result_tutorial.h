#ifndef RESULT_TUTORIAL_H
#define RESULT_TUTORIAL_H

#include "engine/engine.h"
#include "engine/video/anim_sprite.h"
#include "scene/scene_value_equipment.h"
#include "engine/math/scene_vec.h"
#include "engine/video/sprite_oam.h"
#include "scene/actor/scene_event_types.h"

/* The result game and its tutorial share the same task and display objects.
 * Position and velocity use five fractional bits. Identities are tentative. */
struct ResultMarkerFeedback {
    u16 phase, elapsed;
};

/* Widget roles are inferred from the result game and tutorial display updates. */
enum ResultGameWidget {
    RESULT_WIDGET_GAUGE_BASE = 0,
    RESULT_WIDGET_PRESS_MARKER = 1,
    RESULT_WIDGET_PRESS_MARKER_SECONDARY = 2,
    RESULT_WIDGET_TARGET_WINDOW = 3,
    RESULT_WIDGET_PLAYER_MARKER = 4,
    RESULT_WIDGET_TRACKING_INDICATOR = 5,
    RESULT_WIDGET_FIRST_FEEDBACK = 6,
    RESULT_WIDGET_GAUGE_ACCENT = 11,
    RESULT_WIDGET_PRESS_INDICATOR = 12,
    RESULT_WIDGET_GAUGE_FOREGROUND = 13,
    RESULT_WIDGET_TUTORIAL_PROMPT = 14,
};

enum ResultGameKeyframe {
    RESULT_KEYFRAME_GAUGE_BASE = 0xB4,
    RESULT_KEYFRAME_PRESS_MARKER = 0xBD,
    RESULT_KEYFRAME_PRESS_MARKER_SECONDARY = 0xBC,
    RESULT_KEYFRAME_NARROW_TARGET_WINDOW = 0xBE,
    RESULT_KEYFRAME_MEDIUM_TARGET_WINDOW = 0xBF,
    RESULT_KEYFRAME_WIDE_TARGET_WINDOW = 0xC0,
    RESULT_KEYFRAME_MAX_TARGET_WINDOW = 0xC1,
    RESULT_KEYFRAME_PLAYER_MARKER = 0xB8,
    RESULT_KEYFRAME_FEEDBACK = 0xC4,
    RESULT_KEYFRAME_GAUGE_ACCENT = 0xB6,
    RESULT_KEYFRAME_PRESS_INDICATOR = 0xCE,
    RESULT_KEYFRAME_GAUGE_FOREGROUND = 0xB7,
    RESULT_KEYFRAME_TUTORIAL_PROMPT = 0x3D,
};

enum ResultGameTargetWidth {
    RESULT_TARGET_NARROW_HALF_WIDTH = 10,
    RESULT_TARGET_MEDIUM_HALF_WIDTH = 20,
    RESULT_TARGET_WIDE_HALF_WIDTH = 30,
    RESULT_TARGET_MAX_HALF_WIDTH = 40,
};

struct ResultMenu {
    struct Task task;
    struct ContactPosition cameraPosition, initialCameraPosition;
    struct ContactPosition revealStart, revealEnd;
    u8 phaseStart;
    u8 unknown39[3];
    u32 phaseFrame;
    s16 targetLeft, targetRight, targetCenter;
    u16 lastPressScore;
    u8 markerAnimationState, unknown49, nextFeedbackSlot;
    u8 unknown4B[5];
    s32 level;
    s32 startLevel; /* 0x54: level when this round began */
    u8 unknown58[8];
    s32 unknown60, unknown64;
    s32 gaugePosition; /* 0x68: clamped to 0..0x1600; purpose unclear */
    s32 unknown6C;
    u8 unknown70[4];
    void *messageTable, *owner;
    struct SceneValueEquipment transformationResult;
    s32 playerPosition, playerVelocity;
    s32 targetMinimum, targetMaximum, targetPosition;
    u16 trackingScore, trackingSamples, pressScoreTotal, pressSamples;
    s16 elapsed, timer;
    u16 countdown;
    u8 difficulty, phase;
    u8 pressState, pressed, accelerationDelay;
    s8 gaugeBrightness;
    u8 step, alpha, prompt, layer;
    u8 hideLevel, hideTimer;
    u8 equipmentSlot, accessorySlot, wideTimingWindow;
    u8 unknownBD[2], lastTimingGrade;
    u8 pressScore;
    u8 revealPose, unknownC2[2], finishState;
    u8 transformationOutcome; /* 0xC5: which modifier message the result shows (guess) */
    u8 gradeRaised, unknownC7;
    s16 rankChange; /* 0xC8: new definition rank minus the old one (guess) */
    u8 unknownCA[0xA];
    s32 unknownD4;
    s32 preciseCount, closeCount, missedCount;
    u16 meterPalette[16];
    struct AnimSpriteResource primaryResource, secondaryResource;
    struct AnimSprite widgets[15];
    struct SpriteDrawable markers[4];
    u8 callbackPending;
    u8 unknown785[3];
    u32 unknown788;
    struct ResultMarkerFeedback markerFeedback[5];
    u16 completionScript;
    u8 unknown7A2[2];
    void *update;
    void (*gameUpdate)(struct ResultMenu *);
    u16 receiverId, receiverKind; /* 0x7AC: where ResultMenu_SendCommand sends */
    struct SceneEventCommand command;
    u8 unknown7BC[0x38];
};

struct ResultTutorialStep {
    s16 prompt;
    u8 wait, hide;
    int (*run)(struct ResultMenu *);
};

int ResultTutorial_FadeIn(struct ResultMenu *tutorial);
int ResultTutorial_FadeOut(struct ResultMenu *tutorial);
int ResultTutorial_ShowPrompt(struct ResultMenu *tutorial);
int ResultTutorial_HidePrompt(struct ResultMenu *tutorial);
int ResultTutorial_SlideMarkerIn(struct ResultMenu *tutorial);
int ResultTutorial_BlinkPlayer(struct ResultMenu *tutorial);
int ResultTutorial_BlinkTarget(struct ResultMenu *tutorial);
int ResultTutorial_MovePlayer(struct ResultMenu *tutorial, int input);
int ResultTutorial_DemonstrateMovement(struct ResultMenu *tutorial);
int ResultTutorial_RaiseMarker(struct ResultMenu *tutorial);
int ResultTutorial_LowerMarker(struct ResultMenu *tutorial);
int ResultTutorial_DemonstrateTracking(struct ResultMenu *tutorial);
int ResultTutorial_SlideMarkerOut(struct ResultMenu *tutorial);
int ResultTutorial_InitializePressDemo(struct ResultMenu *tutorial);
int ResultTutorial_BlinkPressMarker(struct ResultMenu *tutorial);
void ResultTutorial_Press(struct ResultMenu *tutorial, int pressed);
int ResultTutorial_DemonstrateEarlyPress(struct ResultMenu *tutorial);
int ResultTutorial_DemonstrateLatePress(struct ResultMenu *tutorial);
int ResultTutorial_DemonstrateAccuratePress(struct ResultMenu *tutorial);
int ResultTutorial_BlinkScore(struct ResultMenu *tutorial);
int ResultTutorial_BlinkTimer(struct ResultMenu *tutorial);
int ResultTutorial_BlinkLevel(struct ResultMenu *tutorial);
int ResultTutorial_AnimateLevel(struct ResultMenu *tutorial);
int ResultTutorial_Close(struct ResultMenu *tutorial);
void ResultTutorial_Open(struct ResultMenu *tutorial);
void ResultTutorial_UpdateSequence(struct ResultMenu *tutorial);
u32 ResultTutorial_Finish(struct ResultMenu *tutorial);
int ResultTutorial_ReadScript(struct ResultMenu *tutorial);
int ResultTutorial_Initialize(struct ResultMenu *tutorial, void *owner, void *unused);
void *ResultTutorial_CreateTask(void *a, void *b);

#endif
