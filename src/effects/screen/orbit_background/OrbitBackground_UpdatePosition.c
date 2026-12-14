#include "engine/video/render.h"
#include "effects/screen/orbit_background.h"
#include "bosses/vanargand/vanargand_projectiles.h"
#include "monsters/ghoul_disc.h"
void OrbitBackground_UpdatePosition(struct OrbitBackground *background)
{
    s32 finalZ;
    if (background->holdCamera) {
        if (background->blendFrame <= 6) {
            s32 weight, denominator;
            background->blendFrame++;
            weight = 8 - background->blendFrame;
            denominator = weight + 1;
            background->position.x =
                Div(background->position.x * weight + gCamera.position.x, denominator);
            background->position.y =
                Div(background->position.y * weight + gCamera.position.y, denominator);
            finalZ = Div(background->position.z * weight + gCamera.position.z, denominator);
        } else {
            background->blendFrame = 8;
            background->position.x = gCamera.position.x;
            background->position.y = gCamera.position.y;
            finalZ = (u16)gCamera.position.z;
        }
    } else {
        if (gPlayers[background->playerIndex]->cameraOffsetActive) {
            if (gPlayers[background->playerIndex]->tetherMode == 4)
                background->angle = (gGameState->savedHeading + 128) & 255;
            else
                background->angle = gGameState->savedHeading;
            if (background->blendFrame <= 6) {
                s32 weight, denominator;
                background->blendFrame++;
                weight = 8 - background->blendFrame;
                denominator = weight + 1;
                background->position.x = Div(background->position.x * weight +
                                                 gPlayers[background->playerIndex]->cameraTarget.x,
                                             denominator);
                background->position.y = Div(background->position.y * weight +
                                                 gPlayers[background->playerIndex]->cameraTarget.y,
                                             denominator);
                finalZ = Div(background->position.z * weight +
                                 gPlayers[background->playerIndex]->cameraTarget.z,
                             denominator);
            } else {
                background->blendFrame = 8;
                background->position.x = gPlayers[background->playerIndex]->cameraTarget.x;
                background->position.y = gPlayers[background->playerIndex]->cameraTarget.y;
                finalZ = (u16)gPlayers[background->playerIndex]->cameraTarget.z;
            }
        } else {
            s32 source = gGameState->savedHeading;
            s32 angle = background->angle;
            s32 difference;
            s32 reverse;
            s32 step;
            difference = (source + 256 - angle) & 255;
            reverse = 128 - difference;
            if (Ghoul_Abs(reverse) <= 16) {
                if (difference != 128) {
                    if (difference <= 127) {
                        step = (reverse >> 2) + 1;
                        background->angle = (angle + step) & 255;
                    } else {
                        background->angle = (angle - ((difference - 128) >> 2) + 255) & 255;
                    }
                }
                background->radius = (background->radius * 3 - 300) >> 2;
                if (background->radius < 0) {
                    background->radius = -background->radius;
                    background->angle = gGameState->savedHeading;
                }
            } else {
                if (difference) {
                    if (difference <= 127) {
                        step = (difference >> 2) + 1;
                        background->angle = (angle + step) & 255;
                    } else {
                        step = ((256 - difference) >> 2) + 1;
                        background->angle = (angle + 256 - step) & 255;
                    }
                }
                if (background->radius <= 299)
                    background->radius = (background->radius * 3 + 300) >> 2;
            }
            if (background->blendFrame > 1) {
                s32 denominator;
                background->target.x =
                    gPlayers[background->playerIndex]->body.position.x +
                    VanargandProjectile_Scale(gSineTable[(background->angle + 64) & 255] *
                                              background->radius);
                background->target.y =
                    (((128 - gPlayers[background->playerIndex]->visualSlowdownTimer) * 150) >> 7) +
                    gPlayers[background->playerIndex]->body.position.y;
                background->target.z =
                    (u16)gPlayers[background->playerIndex]->body.position.z +
                    VanargandProjectile_Scale(gSineTable[background->angle & 255] *
                                              background->radius);
                background->blendFrame--;
                denominator = background->blendFrame + 1;
                background->position.x =
                    Div(background->position.x * background->blendFrame + background->target.x,
                        denominator);
                background->position.y =
                    Div(background->position.y * background->blendFrame + background->target.y,
                        denominator);
                finalZ = Div(background->position.z * background->blendFrame + background->target.z,
                             denominator);
            } else {
                background->blendFrame = 0;
                background->position.x =
                    gPlayers[background->playerIndex]->body.position.x +
                    VanargandProjectile_Scale(gSineTable[(background->angle + 64) & 255] *
                                              background->radius);
                background->position.y =
                    (((128 - gPlayers[background->playerIndex]->visualSlowdownTimer) * 150) >> 7) +
                    gPlayers[background->playerIndex]->body.position.y;
                finalZ = (u16)gPlayers[background->playerIndex]->body.position.z +
                         VanargandProjectile_Scale(gSineTable[background->angle & 255] *
                                                   background->radius);
            }
        }
    }
    background->position.z = finalZ;
}
