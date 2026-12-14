#include "npc/story_character/scene_character.h"

void ParticlePool_Destroy(u32);
void SceneMessages_UnregisterReceiver(struct SceneEventReceiver *);

s32 SceneCharacter_OnDestroy(void *context, struct SceneActor *actor)
{
    if (actor->kind == SCENE_CHARACTER_PHANTOM_SABATA)
        ParticlePool_Destroy(actor->work.effects.particleHandle);
    SceneMessages_UnregisterReceiver(&actor->receiver.queue);
}
