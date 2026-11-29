#include "objects/warp_circle/warp_circle.h"
#include "script/script_call_arguments_layout.h"
s32 Script_Call(u32, struct ScriptCallArguments *);
void WarpCircle_EmitScriptParticles(struct WarpCircle *actor)
{
    if (actor->frame <= 31 && !(actor->frame & 3))
        WarpCircle_InitFallingParticle(&actor->particles[actor->frame >> 2], &actor->world);
    actor->frame++;
    if (actor->frame == 64) {
        if (actor->particleScriptId) {
            u32 value;
            struct ScriptCallArguments args;

            args.count = 1;
            args.values = &value;
            value = actor->particleScriptValue;
            Script_Call(actor->particleScriptId, &args);
        }
        if (actor->tetherAccepted && actor->acceptedScriptId)
            Script_Call(actor->acceptedScriptId, 0);
    }
}
