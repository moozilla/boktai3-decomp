#include "npc/story_character/scene_character.h"
#include "global.h"
#include "scene/motion/scene_facing.h"
#include "engine/engine_globals.h"

extern s16 gSineTable[];
int Math_Atan2(int, int);
static inline int scale(int v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}
static inline u32 runAnimation(struct SceneActor *p)
{
    u32 r;
    switch (p->kind) {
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
        case SCENE_CHARACTER_SMITH:
            r = 0;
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
        case SCENE_CHARACTER_TRINITY_BOUND:
        case SCENE_CHARACTER_PHANTOM_SABATA:
            r = 0;
            break;
        case SCENE_CHARACTER_TRINITY:
            r = 9;
            break;
        default:
            r = 0;
            break;
    }
    return r;
}
/* Motion 55 (command 72): Trinity runs to the packet's position (entry 9, her run cycle,
   35E3 anim 17) and stops inside speedSquared; Actor_UpdateRunToPosition without the
   callback test. */
void Trinity_RunToTarget(void *unused, struct SceneActor *p)
{
    struct ContactPosition *pos;
    struct ContactPosition *target;
    int dx;
    int dz;
    u32 distance;
    u32 limit;
    struct ContactPosition *from;
    struct ContactPosition *to;
    int value;
    u8 *out;
    if (p->animationEntered) {
        p->animationEntered = 0;
        p->finished = 0;
        Actor_PlayAnimationEntry(p, runAnimation(p), 1, 0, 4);
        p->animationPhase = 0;
    }
    pos = &p->body.position;
    target = &p->target;
    dx = target->x - pos->x;
    dz = target->z - pos->z;
    distance = dx * dx + dz * dz;
    limit = p->speedSquared;
    from = pos;
    to = target;

    if (distance <= limit) {
        p->body.position = p->target;
        p->finished = 1;
    } else {
        u8 *ap = &p->body.direction;
        struct ContactPosition *vel = &p->body.motion;
        int angle = *ap;
        int speed = p->speed;

        s32 product = speed * gSineTable[(angle + 64) & 255];
        u8 *savedAngle = ap;

        vel->x = scale(product);
        vel->y = 0;
        vel->z = scale(speed * gSineTable[angle]);
        p->targetAngle = Math_Atan2(to->x - from->x, to->z - from->z);
        value = p->targetAngle;
        out = savedAngle;

        *out = value;
        p->facing8 = SceneFacing_EightWay(value);
        p->facing4 = SceneFacing_FourWay(value);
        Actor_PlayAnimationEntry(p, runAnimation(p), 1, 0, 1);
    }
    Actor_PlayFootstepSound(p, 3);
}
