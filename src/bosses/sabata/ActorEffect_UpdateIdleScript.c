#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"
#include "player/slots.h"
struct EffectScriptArgs {
    u32 count;
    s32 *values;
};
s32 Player_IsSlotInActionTwelveOrThirtyEight(s32);

/* Script step SABATA_SCRIPT_STAGE: turn to face the player, then run the stage's script once
 * (with his position and facing as arguments) when the player is free to watch it. */
void ActorEffect_UpdateIdleScript(struct Sabata *sabata)
{
    u32 move;
    struct Sabata *scriptsActor = sabata;
    /* This path fills the argument slots and passes the adjacent uninitialized descriptor. */
    struct {
        s32 values[8];
        struct EffectScriptArgs args;
    } call;
    if (Sabata_TakeStepEntry(sabata)) {
        sabata->base.savedFacing = sabata->base.playerBearings[0];
        move = SABATA_MOVE_TURN;
        sabata->base.actionAnimation = move;
    } else if (sabata->base.actionFinished) {
        s32 busy = Player_IsSlotInActionTwelveOrThirtyEight(0);
        if (!busy) {
            u32 script = scriptsActor->stageScripts[scriptsActor->stage];
            if (script) {
                u32 facing = sabata->base.body.direction;
                struct ContactPosition *position = &sabata->base.body.position;
                u32 mask = 4;
                if (!(gPlayerSlotStatus[0] & mask)) {
                    call.values[0] = position->x;
                    call.values[1] = position->y;
                    call.values[2] = position->z;
                    call.values[3] = facing;
                    Script_Call(script, &call.args);
                }
                scriptsActor->stageScripts[scriptsActor->stage] = busy;
            }
        }
    }
    sabata->base.actionTimer++;
}
