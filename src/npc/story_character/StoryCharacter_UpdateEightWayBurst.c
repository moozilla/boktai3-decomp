#include "npc/story_character/scene_character.h"
#include "global.h"
#include "engine/video/display_animation.h"
#include "engine/engine.h"
#include "engine/math/monster_particle_random.h"
#include "player/player.h"
#include "npc/manager/scene_actor_lifecycle.h"

s32 DisplayAnimation_TestFinished(struct DisplayAnimation *);

s32 ImpactParticleGroup_SpawnRadial(s32, s32, struct ContactPosition *, s32, s32, s32, s32, s32,
                                    s32, s32, s32);
void PlayerCue_BeginModeSeven(struct Player *, s32);

static inline u8 Burst_RollSound(void)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return *(const u8 *)&gRandomTable[gRandomIndex];
}

static inline void Burst_EmitOuter(const u16 *table, u8 variance, s32 angle,
                                   struct ContactPosition *pos)
{
    s32 spread = ParticleRandom_ReadSample(table) & 63;
    ImpactParticleGroup_SpawnRadial(4, 0x26, pos, angle, spread, 12, 10, variance, 8, 8, variance);
}

static inline void Burst_EmitInner(const u16 *table, s32 angle, struct ContactPosition *pos)
{
    s32 spread = ParticleRandom_ReadSample(table) & 63;
    ImpactParticleGroup_SpawnRadial(2, 0x26, pos, angle, spread, 10, 4, 4, 4, 14, 4);
}

static inline u32 Burst_SelectAnimation(u8 kind, u32 selected)
{
    u32 animation;
    switch (kind) {
        case SCENE_CHARACTER_ITEM_SHOP_CLERK:
        case SCENE_CHARACTER_ZAZIE:
        case SCENE_CHARACTER_SWORD_SHOP_CLERK:
        case SCENE_CHARACTER_ACCESSORY_SHOP_CLERK:
        case SCENE_CHARACTER_LADY:
        case SCENE_CHARACTER_CARMILLA:
        case SCENE_CHARACTER_CARMILLA_MEMORY:
        case SCENE_CHARACTER_OLD_MAN:
        case SCENE_CHARACTER_OLD_WOMAN:
        case SCENE_CHARACTER_OLDER_GIRL:
        case SCENE_CHARACTER_UNPLACED_E2FE:
            animation = 0;
            break;
        case SCENE_CHARACTER_SMITH:
            animation = selected;
            break;
        case SCENE_CHARACTER_MARCELLO:
        case SCENE_CHARACTER_UNPLACED_DFCE:
        case SCENE_CHARACTER_YOUNG_MAN:
        case SCENE_CHARACTER_VIOLET:
        case SCENE_CHARACTER_GIRL_WITH_BRAIDS:
        case SCENE_CHARACTER_UNPLACED_DFFE:
        case SCENE_CHARACTER_COFFIN_SHOPKEEPER:
        case SCENE_CHARACTER_UNPLACED_E03E:
        case SCENE_CHARACTER_COACH:
        case SCENE_CHARACTER_ENNIO:
        case SCENE_CHARACTER_LUIS:
        case SCENE_CHARACTER_TRINITY:
        case SCENE_CHARACTER_TRINITY_BOUND:
        case SCENE_CHARACTER_PHANTOM_SABATA:
            animation = 0;
            break;

        default:
            animation = 0;
            break;
    }
    return animation;
}

void StoryCharacter_UpdateEightWayBurst(u32 context, struct SceneActor *p, s32 tick)
{
    u8 variance = 5;
    u32 animation;
    s32 choice;
    u16 *x;
    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        animation = Burst_SelectAnimation(p->kind, 8);

        Actor_PlayAnimationEntry(p, animation, 2, 0, 4);
        p->animationPhase = 0;
        choice = Burst_RollSound();
        if (choice <= 84)
            Sound_PlaySong(0x2DE);
        else if (choice <= 169)
            Sound_PlaySong(0x2DF);
        else
            Sound_PlaySong(0x2E0);
    }
    if ((u8)Callback_InvokeActor(p, p->query) == 1)
        return;
    if ((p->animationPhase == 0) && (tick == 3)) {
        struct ContactPosition position = p->body.position;
        x = &position.x;
        *x += 200;
        Burst_EmitOuter(gRandomTable, 5, 0, &position);
        Burst_EmitOuter(gRandomTable, variance, 64, &position);
        Burst_EmitOuter(gRandomTable, variance, 128, &position);
        Burst_EmitOuter(gRandomTable, 5, 192, &position);

        Burst_EmitInner(gRandomTable, 0, &position);
        Burst_EmitInner(gRandomTable, 64, &position);
        Burst_EmitInner(gRandomTable, 128, &position);
        Burst_EmitInner(gRandomTable, 192, &position);
        PlayerCue_BeginModeSeven(gPlayers[0], 2);
    }
    if (DisplayAnimation_TestFinished(&p->drawable.common)) {
        switch (p->animationPhase) {
            case 0:
                animation = Burst_SelectAnimation(p->kind, 6);

                Actor_PlayAnimationEntry(p, animation, 2, 0, 4);
                p->animationPhase++;
                p->stateFrame = 0;
                break;
            case 1:
                p->finished = 1;
                p->animationPhase++;
                p->stateFrame = 0;
                break;
        }
    }
}
