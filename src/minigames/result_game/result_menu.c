#include "global.h"
#include "minigames/result_game/result_menu.h"
#include "ui/town/shop_item_values.h"
#include "engine/ram.h"
#include "minigames/result_game/result_tutorial.h"
#include "script/script_utility.h"
#include "player/player.h"
#include "scene/collision/contact_position.h"
#include "scene/collision/contact_actor.h"
#include "engine/video/sprite_drawable_api.h"
#include "engine/video/render.h"
#include "engine/video/anim_sprite.h"

// Computes the equipment entry produced by applying a consumable to an equipment slot (element/rank upgrade table lookups, grade bump); used for preview

extern struct SceneValueEquipmentDefinition gEquipmentDefinitions[];

extern struct SceneValueConsumableDefinition gConsumableDefinitions[];

/* The upgrade slots of a definition that a consumable can turn into, in the order tried. */

static const u8 sUpgradeSlots[] = {0, 1, 2, 3, 5};

void Transformation_SetEquipmentGrade(struct SceneValueEquipment *entry,
                                      const struct SceneValueEquipmentDefinition *definition,
                                      u32 grade);

void Transformation_ClearModifiers(struct SceneValueEquipment *entry);

void Transformation_ComputeResultEquipment(u32 equipmentSlot, u32 consumableSlot,
                                           struct SceneValueEquipment *result)
{
    struct SceneValueEquipment *entry = Inventory_GetEquipmentEntry(equipmentSlot);
    s32 id = Inventory_GetConsumableId(consumableSlot);
    struct SceneValueEquipmentDefinition *definition = &gEquipmentDefinitions[entry->kind];
    struct SceneValueConsumableDefinition *item = &gConsumableDefinitions[id];
    struct SceneValueEquipmentDefinition *candidate;
    u32 next, i;

    *result = *entry;
    if (result->condition == 0) {
        u32 element = item->unknownA[1];
        next = definition->unknown18[6];
        if (next != 0xff) {
            candidate = &gEquipmentDefinitions[next];
            if (candidate->unknown1 == element &&
                candidate->descriptionStyleA <= item->unknownA[0]) {
                definition = candidate;
                result->kind = definition->descriptionTitle;
                Transformation_SetEquipmentGrade(result, definition, 0);
                return;
            }
        }
        if (definition->unknown1 != element) {
            Transformation_SetEquipmentGrade(result, definition, 0);
            Transformation_ClearModifiers(result);
        }
    } else if (definition->descriptionStyleA > item->unknownA[0]) {
        if (definition->unknown1 != item->unknownA[1]) {
            next = definition->unknown18[4];
            if (next != 0xff) {
                definition = &gEquipmentDefinitions[next];
                result->kind = definition->descriptionTitle;
                Transformation_SetEquipmentGrade(result, definition, 0);
            }
        }
    } else {
        s32 grade;
        u32 element = item->unknownA[1];
        for (i = 0; i < 5; i++) {
            next = definition->unknown18[sUpgradeSlots[i]];
            if (next != 0xff) {
                candidate = &gEquipmentDefinitions[next];
                if (candidate->unknown1 == element &&
                    candidate->descriptionStyleA <= item->unknownA[0]) {
                    definition = candidate;
                    result->kind = definition->descriptionTitle;
                    Transformation_SetEquipmentGrade(result, definition, 0);
                    return;
                }
            }
        }
        grade = result->grade;
        if (grade <= 1)
            grade++;
        Transformation_SetEquipmentGrade(result, definition, grade);
    }
}

// Called by Transformation_Reveal: computes the result, rolls the modifier chance from the item rank, sets outcome and condition from the minigame score

extern u16 gEffectRandomSamples[];

void Transformation_ComputeResultEquipment(u32 equipmentSlot, u32 consumableSlot,
                                           struct SceneValueEquipment *result);

void Transformation_CopyModifiers(struct SceneValueEquipment *entry,
                                  const struct SceneValueEquipmentDefinition *definition);

void Inventory_MarkEquipmentObtained(u32);

void GameState_ClearConsumableSlot(u32);

s32 Div(s32, s32);

void Transformation_ApplyResult(struct ResultMenu *menu)
{
    struct SceneValueEquipment *entry = Inventory_GetEquipmentEntry(menu->equipmentSlot);
    struct SceneValueConsumableDefinition *item =
        &gConsumableDefinitions[Inventory_GetConsumableId(menu->consumableSlot)];
    struct SceneValueEquipmentDefinition *oldDefinition, *newDefinition;
    s32 chance;
    s32 tracking, press, score;
    u32 kind;
    Transformation_ComputeResultEquipment(menu->equipmentSlot, menu->consumableSlot,
                                          &menu->transformationResult);
    oldDefinition = &gEquipmentDefinitions[entry->kind];
    newDefinition = &gEquipmentDefinitions[menu->transformationResult.kind];
    menu->rankChange = newDefinition->descriptionStyleA - oldDefinition->descriptionStyleA;
    menu->gradeRaised = menu->transformationResult.grade > entry->grade;
    switch (item->unknownA[0]) {
        case 20:
            chance = 0x1999;
            break;
        case 30:
            chance = 0x2666;
            break;
        case 40:
            chance = 0x3333;
            break;
        case 50:
            chance = 0x4000;
            break;
        case 60:
            chance = 0x8000;
            break;
        case 0xff:
            chance = 0x10000;
            break;
        case 10:
        default:
            chance = 0xccc;
            break;
    }
    if (menu->wideTimingWindow)
        chance <<= 1;
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3ff;
    if (gEffectRandomSamples[gEffectRandomTableIndex] < chance) {
        Transformation_CopyModifiers(&menu->transformationResult, newDefinition);
    } else {
        if (entry->kind != menu->transformationResult.kind)
            Transformation_ClearModifiers(&menu->transformationResult);
    }
    if (newDefinition->modifierTextA == 0 && newDefinition->modifierTextB == 0)
        menu->transformationOutcome = 0;
    else if (entry->kind == menu->transformationResult.kind) {
        if (entry->modifierA || entry->modifierB)
            menu->transformationOutcome = 2;
        else if (menu->transformationResult.modifierA || menu->transformationResult.modifierB)
            menu->transformationOutcome = 3;
        else
            menu->transformationOutcome = 1;
    } else if (menu->transformationResult.modifierA || menu->transformationResult.modifierB)
        menu->transformationOutcome = 3;
    else
        menu->transformationOutcome = 1;
    tracking = Div(menu->trackingScore << 8, menu->trackingSamples);
    press = Div(menu->pressScoreTotal << 8, menu->pressSamples);
    score = (tracking * 0x66 + press * 0x99) >> 8;
    if (score > 0x400)
        menu->transformationResult.condition = 1000;
    else if (score > 0x300)
        menu->transformationResult.condition = 750;
    else if (score > 0x200)
        menu->transformationResult.condition = 500;
    else
        menu->transformationResult.condition = 250;
    *entry = menu->transformationResult;
    Inventory_MarkEquipmentObtained(menu->transformationResult.kind);
    kind = menu->transformationResult.kind;
    if ((s32)kind < 0x20)
        gGameState->unlockedEquipment[0] |= 1 << kind;
    else
        gGameState->unlockedEquipment[1] |= 1 << (kind - 0x20);
    GameState_ClearConsumableSlot(menu->consumableSlot);
}

static inline int clamp(int x)
{
    if (x > 999)
        x = 999;
    else if (x < 0)
        x = 0;
    return x;
}

void Transformation_ReportResult(struct ResultMenu *menu)
{
    int values[7];
    struct ScriptUtilityArguments args;
    struct SceneValueEquipment *entry = Inventory_GetEquipmentEntry(menu->equipmentSlot);
    values[0] = clamp(menu->preciseCount);
    values[1] = clamp(menu->closeCount);
    values[2] = clamp(menu->missedCount);
    values[3] = menu->rankChange;
    values[4] = menu->gradeRaised;
    values[5] = menu->transformationOutcome;
    values[6] = entry->condition;
    args.count = 7;
    args.values = values;
    Script_Call(menu->completionScript, &args);
}

void PlayerCue_BeginModeSeven(struct Player *player, s32 mode);

void ImpactBurst_EmitChargeSparkle(int, int, int, int, void *);

void Transformation_Charge(struct ResultMenu *p)
{
    struct Player *actor = gPlayers[0];
    struct Player *positionActor = actor;
    u16 param;
    struct SceneVec pos;
    if (ResultMenu_IsPhaseStart(p)) {
        param = 2;
        ResultMenu_SendCommand(p, 1, 1, &param);
        PlayerCue_BeginModeSeven(actor, 3);
        Sound_PlaySong(0x2e1);
    }
    if (p->phaseFrame - 30 <= 69 && !(p->phaseFrame & 3)) {
        struct SceneVec *out = &pos;
        *out = positionActor->position;
        out->x += 200;
        ImpactBurst_EmitChargeSparkle(2, 0, 0x2000, 64, out);
        Sound_PlaySong(0x1c5);
    }
    if (p->phaseFrame > 99)
        ResultMenu_SetPhase(p, Transformation_Reveal);
    else
        p->phaseFrame++;
}

void PlayerCue_Stand(void *, int);

void Vec16_Lerp(void *, void *, void *, u32, int);

void OrbitingParticles_Create(void *, int, int, int, int);

void FloatingItemEffect_Spawn(int, int, int, int, void *, void *, int, void *);

void PlayerCue_Motion7Front(void *, int, int);

void ScreenTransition_SendCommand(u32 kind, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f);

void ImpactParticleGroup_SpawnRadial(int, int, void *, int, int, int, int, int, int, int, int);

enum { REVEAL_BURST_SPACING = 88 };

void Transformation_Reveal(struct ResultMenu *menu)
{
    struct Player *actor = gPlayers[0];
    struct SceneVec orbit, spawn;
    struct ContactPackedVector burst;
    int i;
    if (ResultMenu_IsPhaseStart(menu)) {
        Transformation_ApplyResult(menu);
        menu->revealStart = menu->cameraPosition;
        menu->revealEnd = actor->position;
        menu->revealPose = 4;
        PlayerCue_Stand(actor, 4);
    }
    if (menu->phaseFrame <= 32)
        Vec16_Lerp(&menu->cameraPosition, &menu->revealStart, &menu->revealEnd, menu->phaseFrame,
                   5);
    if (menu->phaseFrame == 30) {
        orbit = actor->position;
        OrbitingParticles_Create(&orbit, 64, 60, 8, 0);
        Sound_PlaySong(0x29c);
    }
    if (menu->phaseFrame == 90) {
        struct SceneVec *out = &spawn;
        struct SceneVec *origin = &actor->position;
        spawn = actor->position;
        out->x -= 32;
        out->z += 32;
        out->y += 128;
        FloatingItemEffect_Spawn(1, menu->transformationResult.kind, 0, 0, out, origin, 60, menu);
        PlayerCue_Motion7Front(actor, 0, 0);
        Sound_PlaySong(0x110);
    }
    if (menu->phaseFrame == 96 && actor) {
        burst.x = actor->position.x;
        burst.y = actor->position.y + 378;
        burst.z = actor->position.z;
        ScreenTransition_SendCommand(0, 3, 31, 31, 31, 0xfff, 64);
        for (i = 0; i < 3; i++)
            ImpactParticleGroup_SpawnRadial(4, 0x218, &burst, i * REVEAL_BURST_SPACING,
                                            REVEAL_BURST_SPACING, 8, 8, 8, 1, 12, 8);
    }
    if (menu->phaseFrame > 163) {
        ResultMenu_SetPhase(menu, Transformation_Finish);
        PlayerCue_Stand(actor, menu->revealPose);
    } else
        menu->phaseFrame++;
}

void Transformation_Finish(struct ResultMenu *menu)
{
    if (menu->phaseFrame == 60)
        ScreenTransition_SendCommand(1, 5, 4, 4, 4, 0xffff, 0);
    if (menu->phaseFrame > 91) {
        if (menu->completionScript)
            Transformation_ReportResult(menu);
        Task_Kill(menu);
    } else
        menu->phaseFrame++;
}

void AnimSprite_InitLinked(void *, void *, int, int, int, int, int, void *);

int ResultMenu_CreateGraphics(struct ResultMenu *menu)
{
    struct ContactPosition position;
    const struct SpriteEffectTileResource *resource;
    int i;

    ZeroFill8(&position);
    for (i = 0; i < 15; i++)
        AnimSprite_InitLinked(&menu->widgets[i], &menu->primaryResource, 0xb9, 0x11, 0, 0, 60,
                              &position);

    resource = AnimData_FindEntry(0x1c1a);
    for (i = 0; i < 4; i++)
        ParticleSprite_Initialize(&menu->markers[i], resource, 0x11);
    menu->hideLevel = 0;
    menu->hideTimer = 0;
}

s32 Anim_LoadKeyframe(void *anim, void *data, u32 index, u32 mode);

void Anim_SetKeyframes(void *anim, void *data, u32 index, u32 mode, u32 flags);

void *AnimData_FindEntry(s32 id);

static inline void Clamp(s16 *v, s32 lo, s32 hi)
{
    if (*v < lo)
        *v = lo;
    else if (*v > hi)
        *v = hi;
}

s32 ResultGame_InitializeDisplay(struct ResultMenu *menu)
{
    u32 layer = menu->layer;
    s16 frame;
    u32 layer1 = layer + 1;
    s32 halfWidth;
    struct AnimSprite *sprite;
    const struct SpriteEffectTileResource *entry;
    s32 i;
    s32 y;

    switch (gResultGameTargetWidthByDifficulty[menu->difficulty]) {
        case RESULT_TARGET_NARROW_HALF_WIDTH:
            halfWidth = RESULT_TARGET_NARROW_HALF_WIDTH;
            frame = RESULT_KEYFRAME_NARROW_TARGET_WINDOW;
            break;
        case RESULT_TARGET_MEDIUM_HALF_WIDTH:
            halfWidth = RESULT_TARGET_MEDIUM_HALF_WIDTH;
            frame = RESULT_KEYFRAME_MEDIUM_TARGET_WINDOW;
            break;
        case RESULT_TARGET_WIDE_HALF_WIDTH:
            halfWidth = RESULT_TARGET_WIDE_HALF_WIDTH;
            frame = RESULT_KEYFRAME_WIDE_TARGET_WINDOW;
            break;
        default:
            halfWidth = RESULT_TARGET_MAX_HALF_WIDTH;
            frame = RESULT_KEYFRAME_MAX_TARGET_WINDOW;
            break;
    }
    menu->countdown = 0xe10;
    menu->targetCenter = 100;
    menu->targetLeft = menu->targetCenter - halfWidth;
    menu->targetRight = menu->targetCenter + halfWidth;
    Clamp(&menu->targetLeft, 0, 0xb0);
    Clamp(&menu->targetRight, 0, 0xb0);
    menu->lastPressScore = 0;

    sprite = &menu->widgets[RESULT_WIDGET_GAUGE_BASE];
    sprite->position.x = 0;
    Anim_LoadKeyframe(sprite, &menu->primaryResource, RESULT_KEYFRAME_GAUGE_BASE, 0);
    sprite->flags &= ~1;
    sprite->attribute1A = layer;

    sprite = &menu->widgets[RESULT_WIDGET_PRESS_MARKER];
    sprite->position.x = 0;
    Anim_LoadKeyframe(sprite, &menu->primaryResource, RESULT_KEYFRAME_PRESS_MARKER, 0);
    sprite->attribute1A = layer;
    sprite->flags |= 1;

    sprite = &menu->widgets[RESULT_WIDGET_PRESS_MARKER_SECONDARY];
    sprite->position.x = 0;
    Anim_LoadKeyframe(sprite, &menu->primaryResource, RESULT_KEYFRAME_PRESS_MARKER_SECONDARY, 0);
    sprite->flags |= 1;
    sprite->attribute1A = layer;

    sprite = &menu->widgets[RESULT_WIDGET_TARGET_WINDOW];
    sprite->position.x = menu->targetCenter;
    Anim_LoadKeyframe(sprite, &menu->primaryResource, frame, 0);
    sprite->flags |= 1;

    sprite = &menu->widgets[RESULT_WIDGET_PLAYER_MARKER];
    sprite->position.x = menu->lastPressScore - 0xb0;
    Anim_LoadKeyframe(sprite, &menu->primaryResource, RESULT_KEYFRAME_PLAYER_MARKER, 0);
    sprite->attribute1A = layer1;
    sprite->flags &= ~1;
    CpuSet(gPaletteBankData + 0x75a0, menu->meterPalette, 0x04000008);
    sprite->paletteBank = 0x8100;
    sprite->palette = menu->meterPalette - 48; /* three banks below the meter colors */

    sprite = &menu->widgets[RESULT_WIDGET_TRACKING_INDICATOR];
    sprite->position.x = 0;
    Anim_SetKeyframes(sprite, &menu->primaryResource, 1, 1, 0);
    sprite->flags &= ~1;

    sprite = &menu->widgets[RESULT_WIDGET_FIRST_FEEDBACK];
    y = 0x20;
    for (i = 0; i < 5; i++, sprite++, y += 8) {
        sprite->position.x = 8;
        sprite->position.y = y;
        Anim_LoadKeyframe(sprite, &menu->primaryResource, RESULT_KEYFRAME_FEEDBACK, 0);
        sprite->attribute1A = 0;
        sprite->flags |= 1;
    }
    menu->cameraPosition = menu->initialCameraPosition;

    sprite = &menu->widgets[RESULT_WIDGET_GAUGE_ACCENT];
    Anim_LoadKeyframe(sprite, &menu->primaryResource, RESULT_KEYFRAME_GAUGE_ACCENT, 0);
    sprite->flags &= ~1;
    sprite->attribute1A = layer1;

    sprite = &menu->widgets[RESULT_WIDGET_PRESS_INDICATOR];
    Anim_LoadKeyframe(sprite, &menu->primaryResource, RESULT_KEYFRAME_PRESS_INDICATOR, 0);
    sprite->flags |= 1;
    sprite->attribute1A = layer;

    sprite = &menu->widgets[RESULT_WIDGET_GAUGE_FOREGROUND];
    Anim_LoadKeyframe(sprite, &menu->primaryResource, RESULT_KEYFRAME_GAUGE_FOREGROUND, 0);
    sprite->flags &= ~1;
    sprite->attribute1A = layer;

    entry = AnimData_FindEntry(0x1c1a);
    for (i = 0; i < 4; i++) {
        struct SpriteDrawable *q = &menu->markers[i];
        Effect_SetOrigin(q, -8, -8);
        SpriteDrawable_SelectTileFrame(q, entry, 0x33);
        q->priority = 0;
        ZeroFill8(&q->position);
    }
    menu->markers[0].position.x = 0x59;
    menu->markers[0].position.y = 0x78;
    menu->markers[0].position.z = 0;

    sprite = &menu->widgets[RESULT_WIDGET_TUTORIAL_PROMPT];
    sprite->position.x = -8;
    sprite->position.y = -0x48;
    sprite->position.z = 0;
    Anim_LoadKeyframe(sprite, &menu->primaryResource, RESULT_KEYFRAME_TUTORIAL_PROMPT, 0);
    sprite->flags |= 1;
    Anim_SetKeyframes(sprite, &menu->primaryResource, 0, 1, 0);
    sprite->attribute1A = 0;
    return 0;
}

void ResultMenu_EnqueueMarker(struct ResultMenu *menu)
{
    struct ResultMarkerFeedback *feedback = &menu->markerFeedback[menu->nextFeedbackSlot];
    struct AnimSprite *sprite = &menu->widgets[6 + menu->nextFeedbackSlot];
    Anim_LoadKeyframe(sprite, &menu->primaryResource, menu->lastTimingGrade + 0xc2, 0);
    sprite->flags &= ~0x201;
    feedback->phase = 1;
    feedback->elapsed = 0;
    if (++menu->nextFeedbackSlot > 4)
        menu->nextFeedbackSlot = 0;
}

enum ResultMarkerFeedbackPhase {
    FEEDBACK_INACTIVE,
    FEEDBACK_ENTERING,
    FEEDBACK_HOLDING,
    FEEDBACK_LEAVING,
};

void ResultMenu_UpdateMarkers(struct ResultMenu *p)
{
    struct ResultMarkerFeedback *s = p->markerFeedback;
    struct AnimSprite *g = &p->widgets[6];
    int i;
    for (i = 0; i < 5; i++, s++, g++) {
        switch (s->phase) {
            case FEEDBACK_INACTIVE:
                break;
            case FEEDBACK_ENTERING:
                g->position.x = (8 - s->elapsed) * 8 + 4;
                if (s->elapsed > 7) {
                    g->position.x = 4;
                    s->phase = FEEDBACK_HOLDING;
                    s->elapsed = 0;
                }
                break;
            case FEEDBACK_HOLDING:
                if (s->elapsed > 63) {
                    s->phase = FEEDBACK_LEAVING;
                    s->elapsed = 0;
                    g->flags |= 0x200;
                }
                break;
            case FEEDBACK_LEAVING:
                if (s->elapsed > 7) {
                    s->phase = FEEDBACK_INACTIVE;
                    s->elapsed = 0;
                    g->flags = (g->flags & ~0x200) | 1;
                }
                break;
        }
        s->elapsed++;
    }
}

void ResultGame_ShowPressMarker(struct ResultMenu *menu)
{
    struct AnimSprite *sprite = &menu->widgets[1];
    sprite->position.x = menu->pressScore;
    AnimSprite_Show(sprite);
}

void ResultGame_HidePressMarker(struct ResultMenu *menu)
{
    AnimSprite_Hide(&menu->widgets[1]);
}

void ResultGame_ShowTargetMarker(struct ResultMenu *menu)
{
    AnimSprite_Show(&menu->widgets[3]);
}

void ResultGame_HideTargetMarker(struct ResultMenu *menu)
{
    AnimSprite_Hide(&menu->widgets[3]);
}

void ResultGame_SetTrackingVisibility(struct ResultMenu *menu)
{
    struct AnimSprite *sprite;
    sprite = &menu->widgets[5];
    sprite->flags &= ~1;
    sprite = &menu->widgets[12];
    sprite->flags |= 1;
}

void ResultGame_SetPressVisibility(struct ResultMenu *menu)
{
    struct AnimSprite *sprite;
    sprite = &menu->widgets[5];
    sprite->flags |= 1;
    sprite = &menu->widgets[12];
    sprite->flags &= ~1;
}

s32 SceneMessages_Send(struct SceneEventCommand *);

int ResultMenu_SendCommand(struct ResultMenu *menu, int command, int count, u16 *args)
{
    struct SceneEventCommand *packet = &menu->command;
    packet->id = menu->receiverId;
    packet->receiverKind = menu->receiverKind;
    packet->trigger = 0;
    packet->unknown4 = 0;
    packet->kind = command;
    packet->argumentCount = count;
    if (args && count > 0) {
        u16 *src = args;
        u16 *out;
        int n;
        out = (u16 *)&menu->command.value;
        n = count;
        do {
            *out++ = *src++;
        } while (--n);
    }
    SceneMessages_Send(packet);
    return 0;
}

// Per-frame result minigame display: clamps gauge/positions, updates marker sprites and animations, level tiles, countdown timer, press indicator and ga

s32 Anim_Step(void *anim, void *data);

void Bg_SetTilemapEntry(u32 n, s32 x, s32 y, u32 a, u32 b, u32 c);

void Text_DrawNumber(int, int, int, int, int, int, int);

s32 Mod(s32, s32);

static inline void ClampToGauge(s32 *v)
{
    if (*v < 0)
        *v = 0;
    else if (*v > 0x1600)
        *v = 0x1600;
}

s32 ResultMenu_UpdateDisplay(struct ResultMenu *menu)
{
    s32 i;
    u32 hideTime;
    s32 minutes, seconds;
    s32 brightness, red, green, blue;
    u16 *colors;
    s32 position, left;
    s16 *range;
    struct AnimSprite *sprite;
    if (menu->gaugePosition > 0x1600)
        menu->gaugePosition = 0x1600;
    else if (menu->gaugePosition < 0)
        menu->gaugePosition = 0;
    menu->lastPressScore = menu->gaugePosition >> 5;
    ClampToGauge(&menu->playerPosition);
    ClampToGauge(&menu->targetPosition);
    menu->lastPressScore = menu->playerPosition >> 5;
    menu->targetCenter = menu->targetPosition >> 5;
    sprite = &menu->widgets[4];
    sprite->position.x = menu->lastPressScore - 0xb0;
    range = &menu->targetLeft;
    position = (s16)menu->lastPressScore;
    left = *range;
    sprite = &menu->widgets[5];
    if (position < left) {
        if (menu->markerAnimationState != 1) {
            menu->markerAnimationState = 1;
            Anim_SetKeyframes(sprite, &menu->primaryResource, 1, 1, 0);
        }
    } else if (position < menu->targetRight) {
        if (menu->markerAnimationState != 2) {
            menu->markerAnimationState = 2;
            Anim_SetKeyframes(sprite, &menu->primaryResource, 2, 1, 0);
        }
    } else if (menu->markerAnimationState != 3) {
        menu->markerAnimationState = 3;
        Anim_SetKeyframes(sprite, &menu->primaryResource, 3, 1, 0);
    }
    for (i = 0; i < 15; i++)
        Anim_Step(&menu->widgets[i], &menu->primaryResource);
    sprite = &menu->widgets[3];
    sprite->position.x = menu->targetCenter;
    if (menu->hideLevel) {
        for (i = -1; i <= 10; i++)
            Bg_SetTilemapEntry(menu->layer, i + 4, 0x12, 1, 0, 0xf);
    } else {
        for (i = 0; i < (u32)menu->level; i++)
            Bg_SetTilemapEntry(menu->layer, i + 4, 0x12, 0x5d, 0, 0xd);
        for (; i <= 9; i++)
            Bg_SetTilemapEntry(menu->layer, i + 4, 0x12, 0x5e, 0, 0xd);
    }
    hideTime = menu->hideTimer;
    if (hideTime) {
        Bg_SetTilemapEntry(menu->layer, 0x15, 0x12, 1, 0, 0xf);
        Bg_SetTilemapEntry(menu->layer, 0x16, 0x12, 1, 0, 0xf);
        Bg_SetTilemapEntry(menu->layer, 0x17, 0x12, 1, 0, 0xf);
        Bg_SetTilemapEntry(menu->layer, 0x18, 0x12, 1, 0, 0xf);
        Bg_SetTilemapEntry(menu->layer, 0x19, 0x12, 1, 0, 0xf);
    } else {
        Div(Mod(menu->countdown, 60) * 100, 60);
        seconds = Div(menu->countdown, 60);
        minutes = Div(seconds, 60);
        seconds = Mod(seconds, 60);
        Text_DrawNumber(menu->layer, 0x15, 0x12, minutes, 0x11, 2, 0xd);
        Text_DrawNumber(menu->layer, 0x18, 0x12, seconds, 0x11, 2, 0xd);
        Bg_SetTilemapEntry(menu->layer, 0x17, 0x12, 0x2c, hideTime, 0xd);
    }
    sprite = &menu->widgets[12];
    if (menu->pressed) {
        if (menu->pressed <= 3)
            Anim_LoadKeyframe(sprite, &menu->primaryResource, 0xcf, 0);
        else
            Anim_LoadKeyframe(sprite, &menu->primaryResource, 0xd0, 0);
        if (++menu->pressed > 10)
            menu->pressed = 0;
    } else
        Anim_LoadKeyframe(sprite, &menu->primaryResource, 0xce, 0);
    colors = (u16 *)(gPaletteBankData + 0x75a0);
    brightness = menu->gaugeBrightness;
    red = (0x20 - brightness) * 31;
    red = (red + (colors[15] & 31) * brightness) >> 5;
    green = ((0x20 - brightness) * 4 + ((colors[15] >> 5) & 31) * brightness) >> 5;
    blue = (((colors[15] >> 10) & 31) * brightness) >> 5;
    menu->meterPalette[15] = (red & 31) + ((green & 31) << 5) + ((blue & 31) << 10);
    ResultMenu_UpdateMarkers(menu);
#ifdef UBFIX
    /* Falls off the end: the result is ResultMenu_UpdateMarkers's leftover r0, and no caller
     * reads it. */
    return 0;
#endif
}

void Anim_Remove(void *);

void Effect_Remove(void *);

int ResultMenu_DestroyGraphics(struct ResultMenu *menu)
{
    int i;
    for (i = 0; i < 15; i++)
        Anim_Remove(&menu->widgets[i]);
    for (i = 0; i < 4; i++)
        Effect_Remove(&menu->markers[i]);
}

void ResultMenu_UpdateIntro(struct ResultMenu *p)
{
    if (ResultMenu_IsPhaseStart(p)) {
        p->layer = ResultMenu_ConfigureLayers(0xe, 0);
        ResultGame_InitializeDisplay(p);
        ScreenTransition_SendCommand(0, 5, 4, 4, 4, 0xFFFF, 0);
        PlayerCue_BeginModeSeven(gPlayers[0], 0);
    }
    if (p->phaseFrame > 0x1f)
        ResultMenu_SetPhase(p, ResultMenu_Countdown);
    else
        p->phaseFrame++;
}

void ResultMenu_Countdown(struct ResultMenu *menu)
{
    if (ResultMenu_IsPhaseStart(menu))
        ResultMenu_SendCommand(menu, 0x31, 0, 0);
    if (menu->phaseFrame > 239)
        ResultMenu_SetPhase(menu, ResultGame_Update);
    else {
        if (Mod(menu->phaseFrame, 61) == 60)
            Sound_PlaySong(0x21c);
        menu->phaseFrame++;
    }
}

void ResultGame_SetUpdateCallback(struct ResultMenu *menu, void (*callback)(struct ResultMenu *))
{
    menu->gameUpdate = callback;
    menu->callbackPending = 1;
    menu->unknown788 = 0;
    menu->phase = 0;
    menu->timer = 0;
    menu->elapsed = 0;
}

extern u16 gUnknown_03005260[];

void ResultGame_UpdatePlayerMarker(struct ResultMenu *menu)
{
    u32 jump = gUnknown_03005260[1] & 1;
    if (jump) {
        menu->playerVelocity = gResultGamePlayerVelocityByLevel[menu->level];
        Sound_PlaySong(0x3ec);
    } else if (menu->playerVelocity > 0) {
        menu->playerVelocity = 0;
        menu->accelerationDelay = 0;
    } else if (menu->accelerationDelay < gResultGameAccelerationDelayByLevel[menu->level]) {
        menu->playerVelocity = 0;
        menu->accelerationDelay++;
    } else {
        menu->playerVelocity -= gResultGameDecelerationByLevel[menu->level];
        if (menu->playerVelocity < -22)
            menu->playerVelocity = -22;
    }
    menu->playerPosition += menu->playerVelocity;
}

void ResultGame_ScoreAlignment(struct ResultMenu *menu)
{
    int delta = menu->playerPosition - menu->targetPosition;
    int limit, value, width;
    if (delta < 0)
        delta = -delta;
    limit = menu->wideTimingWindow ? 160 : 96;
    width = gResultGameTargetWidthByDifficulty[menu->difficulty] << 5;
    value = menu->trackingScore;
    if (delta <= limit) {
        value += 5;
        if (value > 65535)
            value = 65535;
        menu->trackingScore = value;
        menu->preciseCount++;
        if (menu->lastTimingGrade) {
            Sound_StopSong(0x3ee);
            Sound_PlaySong(0x3ed);
        }
        menu->lastTimingGrade = 0;
    } else if (delta <= width) {
        value += 3;
        if (value > 65535)
            value = 65535;
        menu->trackingScore = value;
        menu->closeCount++;
        if (delta > 320)
            Sound_StopSong(0x3ed);
        if (menu->lastTimingGrade != 1)
            Sound_StopSong(0x3ee);
        menu->lastTimingGrade = 1;
    } else {
        if (value > 65535)
            value = 65535;
        menu->trackingScore = value;
        menu->missedCount++;
        if (menu->lastTimingGrade != 2) {
            Sound_StopSong(0x3ed);
            Sound_PlaySong(0x3ee);
        }
        menu->lastTimingGrade = 2;
    }
    ResultMenu_EnqueueMarker(menu);
    menu->trackingSamples++;
}

/* Half width of the target window per difficulty, in pixels. */
const u8 gResultGameTargetWidthByDifficulty[] = {40, 40, 30, 30, 20, 20, 10, 10};
/* Player marker speed, delay before it accelerates, and its deceleration, per sun level. */
const s32 gResultGamePlayerVelocityByLevel[] = {112, 144, 176, 176, 208, 208,
                                                240, 240, 272, 272, 272};
const u8 gResultGameAccelerationDelayByLevel[] = {1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5};
const u8 gResultGameDecelerationByLevel[] = {10, 9, 9, 8, 8, 8, 7, 7, 7, 6, 6};

static const u8 sResultGameTargetRangeByDifficulty[][2] = {{0x68, 0x80}, {0x64, 0x84}, {0x60, 0x88},
                                                           {0x5C, 0x8C}, {0x58, 0x98}, {0x50, 0x9C},
                                                           {0x48, 0xA0}, {0x40, 0xA4}};

void ResultGame_TrackTarget(struct ResultMenu *p)
{
    int speed = gResultGameTargetSpeedByDifficulty[p->difficulty];

    switch (p->phase) {
        case 0:
            p->playerPosition = 0;
            p->playerVelocity = 0;
            p->accelerationDelay = 0;
            p->targetPosition = 0;
            p->targetMinimum = sResultGameTargetRangeByDifficulty[p->difficulty][0] << 5;
            p->targetMaximum = sResultGameTargetRangeByDifficulty[p->difficulty][1] << 5;
            ++p->phase;
            p->timer = 0;
            p->elapsed = 0;
            p->gaugeBrightness = 32;
            p->lastTimingGrade = 255;
            ResultGame_HidePressMarker(p);
            ResultGame_ShowTargetMarker(p);
            ResultGame_SetTrackingVisibility(p);
            Sound_PlaySong(0x4b1);
            break;

        case 1:
            p->playerPosition += 176;
            p->targetPosition = p->playerPosition;
            if (p->targetPosition >= p->targetMaximum) {
                p->phase = 4;
                p->elapsed = 0;
            }
            break;

        case 2:
            p->targetPosition += speed;
            ResultGame_UpdatePlayerMarker(p);
            if ((p->elapsed & 15) == 0)
                ResultGame_ScoreAlignment(p);
            if (p->targetPosition >= p->targetMaximum) {
                ++p->phase;
                p->timer = 30;
            }
            break;

        case 3:
            ResultGame_UpdatePlayerMarker(p);
            if ((p->elapsed & 15) == 0)
                ResultGame_ScoreAlignment(p);
            if (p->timer <= 0)
                ++p->phase;
            break;

        case 4:
            p->targetPosition -= speed;
            ResultGame_UpdatePlayerMarker(p);
            if ((p->elapsed & 15) == 0)
                ResultGame_ScoreAlignment(p);
            if (p->targetPosition <= p->targetMinimum) {
                ++p->phase;
                p->timer = 10;
            }
            break;

        case 5:
            ResultGame_UpdatePlayerMarker(p);
            if ((p->elapsed & 15) == 0)
                ResultGame_ScoreAlignment(p);
            if (p->timer <= 0)
                p->phase = 2;
            break;

        case 6:
            p->playerPosition -= 176;
            if (p->playerPosition <= 0) {
                p->playerPosition = 0;
                ResultGame_SetUpdateCallback(p, ResultGame_TimedPress);
                if (p->finishState == 1)
                    p->finishState = 2;
            }
            break;
    }

    p->gaugeBrightness = 32 - Div(p->elapsed << 5, 1200);
    --p->timer;
    if (++p->elapsed > 1200)
        p->elapsed = 1200;
    if (p->phase != 6 && (p->finishState == 1 || p->elapsed > 1199)) {
        Sound_StopSong(0x3ed);
        Sound_StopSong(0x3ee);
        p->phase = 6;
        p->gaugeBrightness = 0;
        ResultGame_HideTargetMarker(p);
    }
}

void ResultGame_ScorePress(struct ResultMenu *p)
{
    int delta = p->playerPosition - p->targetPosition;
    int limit, value, width;
    if (delta < 0)
        delta = -delta;
    limit = p->wideTimingWindow ? 160 : 96;
    width = gResultGameTargetWidthByDifficulty[p->difficulty] << 5;
    value = p->pressScoreTotal;
    if (delta <= limit) {
        value += 5;
        if (value > 65535)
            value = 65535;
        p->pressScoreTotal = value;
        ++p->preciseCount;
        p->lastTimingGrade = 0;
        Sound_PlaySong(0x394);
    } else if (delta <= width) {
        value += 3;
        if (value > 65535)
            value = 65535;
        p->pressScoreTotal = value;
        ++p->closeCount;
        p->lastTimingGrade = 1;
        Sound_PlaySong(0x395);
    } else {
        if (value > 65535)
            value = 65535;
        p->pressScoreTotal = value;
        ++p->missedCount;
        p->lastTimingGrade = 2;
        Sound_PlaySong(0x396);
    }
    ResultMenu_EnqueueMarker(p);
    ++p->pressSamples;
}

void ResultGame_HandlePress(struct ResultMenu *menu)
{
    if ((s8)menu->pressState == 0 && (gUnknown_03005260[1] & 1)) {
        ResultMenu_SendCommand(menu, 0x34, 0, 0);
        menu->pressState = 1;
        menu->pressed = 1;
        ResultGame_ScorePress(menu);
        menu->pressScore = menu->playerPosition >> 5;
        ResultGame_ShowPressMarker(menu);
    }
}

enum ResultPressState { RESULT_PRESS_READY = 0, RESULT_PRESS_DISABLED = 255 };

void ResultGame_TimedPress(struct ResultMenu *p)
{
    switch (p->phase) {
        case 0:
            p->playerPosition = 0;
            p->gaugeBrightness = 0;
            p->targetPosition = 1536;
            ResultGame_ShowTargetMarker(p);
            ResultGame_SetPressVisibility(p);
            p->pressState = RESULT_PRESS_DISABLED;
            p->pressed = 0;
            ++p->phase;
            p->lastTimingGrade = 255;
            PlayerCue_BeginModeSeven(gPlayers[0], 1);
            ResultMenu_SendCommand(p, 0x35, 0, 0);
            Sound_PlaySong(0x4b2);
            break;
        case 1:
            ++p->phase;
            p->timer = 60;
            p->elapsed = 0;
            p->pressState = RESULT_PRESS_DISABLED;
            p->pressed = 0;
            break;
        case 2:
            if (p->timer <= 0)
                ++p->phase;
            break;
        case 3:
            p->playerPosition += 1024;
            p->pressState = RESULT_PRESS_DISABLED;
            if (p->playerPosition > 5631) {
                p->playerPosition = 5632;
                ++p->phase;
                p->pressState = RESULT_PRESS_READY;
            }
            break;
        case 4:
            p->playerPosition -= gResultGamePressStepByLevel[p->level];
            ResultGame_HandlePress(p);
            if (p->playerPosition <= 0) {
                if ((s8)p->pressState == RESULT_PRESS_READY) {
                    ResultGame_ScorePress(p);
                    ResultGame_HidePressMarker(p);
                    ResultMenu_SendCommand(p, 0x34, 0, 0);
                    p->pressed = 1;
                }
                p->pressState = RESULT_PRESS_DISABLED;
                p->playerPosition = 0;
                p->phase = 3;
                if (p->finishState == 1 || p->elapsed > 899) {
                    ResultGame_SetUpdateCallback(p, ResultGame_TrackTarget);
                    ResultGame_HideTargetMarker(p);
                    ResultGame_HidePressMarker(p);
                    if (p->finishState == 1) {
                        p->finishState = 2;
                    } else {
                        ResultMenu_SendCommand(p, 0x36, 0, 0);
                        PlayerCue_BeginModeSeven(gPlayers[0], 0);
                    }
                }
            }
            break;
    }
    p->gaugeBrightness = Div(p->elapsed << 5, 900);
    ++p->elapsed;
    --p->timer;
    if (p->elapsed > 900)
        p->elapsed = 900;
}

/* Target window speed per difficulty. */
const u8 gResultGameTargetSpeedByDifficulty[] = {8, 8, 9, 9, 10, 11, 13, 16};
/* How far a press pushes the player marker back, per sun level. */
const s32 gResultGamePressStepByLevel[] = {64, 72, 80, 84, 88, 96, 104, 112, 120, 128, 132};
