#include "monsters/armor/scene_combat_colliders.h"
const struct ArmorAnimationRequest gActorControllerArmorTransitionAnimations[4] = {
    {0x23}, {0x23}, {0x23, 1}, {0x23, 1}};

/* tentative: state machine on 0xB40 starting armor animation, playing songs by armor type */

void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Sound_PlaySongChecked(u32 a);
void Armor_InitPaletteBanks(void *p);
void DirectionalActor_TryBeginState(void *p, u32 a);

void ActorController_UpdateArmorAnimationTransition(struct SceneCombatActor *actor)
{
    u32 song;

    switch (actor->actionPhase) {
        case 0:
            Armor_SetAnimationFromStart(
                actor,
                &gActorControllerArmorTransitionAnimations[((actor->heading + 0x60) >> 6) & 3]);
            actor->actionPhase++;
            actor->actionReady = 0;
            SceneCombatActor_SelectFirstCollider(actor);
            actor->flags &= ~ARMOR_FLAG_MOVING;
            switch (actor->kind) {
                case ARMOR_KIND_EARTH_PLUS:
                case ARMOR_KIND_CLOUD_PLUS:
                case ARMOR_KIND_FLAME_PLUS:
                case ARMOR_KIND_FROST_PLUS:
                case ARMOR_KIND_DUAL_PLUS:
                case ARMOR_KIND_DUAL_PLUS_REVERSED:
                    Armor_InitPaletteBanks(actor);
                    Sound_PlaySongChecked(0x14B);
                    break;
            }
            return;
        case 1:
            switch (actor->kind) {
                case ARMOR_KIND_BRONZE:
                case ARMOR_KIND_IRON:
                    if (actor->anim.frameIndex != 3)
                        break;
                    song = 0xBE;
                    goto play;
                case ARMOR_KIND_EARTH:
                case ARMOR_KIND_FLAME:
                case ARMOR_KIND_BLACK_KNIGHT:
                case ARMOR_KIND_DUAL:
                    if (actor->anim.frameIndex != 3)
                        break;
                    song = 0x5AB;
                    goto play;
                case ARMOR_KIND_CLOUD:
                case ARMOR_KIND_FROST:
                case ARMOR_KIND_DUAL_REVERSED:
                    if (actor->anim.frameIndex != 3)
                        break;
                    song = 0xBF;
                    goto play;
                case ARMOR_KIND_EARTH_PLUS:
                case ARMOR_KIND_CLOUD_PLUS:
                case ARMOR_KIND_FLAME_PLUS:
                case ARMOR_KIND_FROST_PLUS:
                case ARMOR_KIND_DUAL_PLUS:
                case ARMOR_KIND_DUAL_PLUS_REVERSED:
                    if (actor->anim.frameIndex != 9)
                        break;
                    song = 0xC3;
                play:
                    Sound_PlaySongChecked(song);
                    actor->actionPhase++;
                    break;
            }
        case 2:
            if (actor->animationComplete) {
                actor->actionReady = 1;
                DirectionalActor_TryBeginState(actor, ARMOR_ACTION_STAND);
            }
            break;
    }
}
