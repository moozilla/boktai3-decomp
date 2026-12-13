#include "objects/markers/interaction_marker.h"
#include "engine/word_flags.h"
void InteractionMarker_TickIdle(struct InteractionMarker *marker)
{
    if ((!(gEngineFlags & 0x200)) && (marker->inputCooldown <= 9)) {
        marker->inputCooldown++;
    }
    if (InteractionMarker_IsPlayerNearby(marker)) {
        if (marker->nearby != 1) {
            Sound_PlaySong(0x198);
            marker->nearby = 1;
        }
        if (marker->activationFrame <= 7) {
            marker->activationFrame++;
        }
        if (marker->height <= 22) {
            marker->height += 2;
        } else {
            marker->height = 24;
        }
        if (Flags_MaskedWord(1, gPlayerSlotStatus)) {
            if (gPadState[0].pressed & A_BUTTON) {
                struct Player *player = gPlayers[0];
                if (!Flags_MaskedWord(0x100000, &player->statusFlags) &&
                    marker->inputCooldown > 9) {
                    marker->activationFrame = 8;
                    ScriptUtility_SetControlFlag(1);
                    PlayerCue_WalkTo(gPlayers[0], &marker->position, 0, 4);
                    InteractionMarker_SetState(marker, InteractionMarker_TickInteraction);
                }
            }
        }
    } else {
        if (marker->nearby != 0) {
            Sound_PlaySong(0x199);
            marker->nearby = 0;
        }
        if (marker->activationFrame != 0) {
            marker->activationFrame--;
        }
        if (marker->height > 2) {
            marker->height -= 2;
        } else {
            marker->height = 0;
        }
    }
    if (marker->height == 0) {
        marker->primary.sprite.flags |= 1;
    } else {
        marker->primary.sprite.flags &= ~1;
        marker->primary.sprite.position.y = marker->position.y + marker->height;
    }
    if (marker->activationFrame > 7) {
        AnimData_SelectPaletteBank(&marker->primary.graphics, marker->paletteBase + 2);
    } else if (marker->activationFrame != 0) {
        AnimData_SelectPaletteBank(&marker->primary.graphics, marker->paletteBase + 1);
    } else {
        AnimData_SelectPaletteBank(&marker->primary.graphics, marker->paletteBase);
    }
}
