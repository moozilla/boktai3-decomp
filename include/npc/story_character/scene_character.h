#ifndef GUARD_SCENE_CHARACTER_H
#define GUARD_SCENE_CHARACTER_H

#include "npc/manager/scene_actor_lifecycle.h"

/* The scene characters: townspeople, shopkeepers, Trinity, Carmilla and Phantom Sabata as the
 * story scripts place them (SceneCharacter_PlaceFromScript) and the cutscenes move them
 * (docs/subsystems/npc.md). The object is a struct SceneActor.
 *
 * The kind is the script's character id: place_character(id: ...) passes it as -kind, and
 * actor_name_of (script 1154) gives each id its instance name. Who each id is comes from the
 * dialogue its talk procedure opens and the cutscene lines spoken around it; ids with no line of
 * their own are named for the room that places them. Kinds 1 (Otenko) and 2 (Kuro) are separate
 * objects (src/npc/otenko, src/npc/kuro). */
enum SceneCharacterKind {
    SCENE_CHARACTER_ITEM_SHOP_CLERK = 4,       /* placed by item_shop (script 1985) */
    SCENE_CHARACTER_ZAZIE = 5,                 /* "Girl in Knee Socks", the coffin bike shop */
    SCENE_CHARACTER_SWORD_SHOP_CLERK = 6,      /* placed by sword_shop (1918) */
    SCENE_CHARACTER_ACCESSORY_SHOP_CLERK = 7,  /* placed by accessory_shop (2042) */
    SCENE_CHARACTER_LADY = 8,                  /* "Mysterious Woman", lady_records */
    SCENE_CHARACTER_CARMILLA = 9,              /* "Phantom Girl" */
    SCENE_CHARACTER_CARMILLA_MEMORY = 10,      /* Carmilla beside Sabata in cutscene 45's memory */
    SCENE_CHARACTER_OLD_MAN = 11,
    SCENE_CHARACTER_OLD_WOMAN = 12,
    SCENE_CHARACTER_OLDER_GIRL = 13,
    SCENE_CHARACTER_UNPLACED_E2FE = 14,        /* no script places 14, 17, 21 or 23; named by sprite */
    SCENE_CHARACTER_SMITH = 15,
    SCENE_CHARACTER_MARCELLO = 16,
    SCENE_CHARACTER_UNPLACED_DFCE = 17,
    SCENE_CHARACTER_YOUNG_MAN = 18,
    SCENE_CHARACTER_VIOLET = 19,
    SCENE_CHARACTER_GIRL_WITH_BRAIDS = 20,
    SCENE_CHARACTER_UNPLACED_DFFE = 21,        /* child height, like Violet and the girl with braids */
    SCENE_CHARACTER_COFFIN_SHOPKEEPER = 22,
    SCENE_CHARACTER_UNPLACED_E03E = 23,
    SCENE_CHARACTER_COACH = 24,                /* "Sunglasses Man" */
    SCENE_CHARACTER_ENNIO = 25,                /* ennio_clock_shop */
    SCENE_CHARACTER_LUIS = 26,
    SCENE_CHARACTER_TRINITY = 27,              /* "Boy in Blue Poncho" */
    SCENE_CHARACTER_TRINITY_BOUND = 28,        /* Trinity tied up (sprite 35E3 variant 1) */
    SCENE_CHARACTER_PHANTOM_SABATA = 29,       /* Sabata's phantom (Django's sprite, DE23) */
    SCENE_CHARACTER_LAST_TOWNSPERSON = 42,     /* 30-42 share sprite DFCE; unnamed */
    SCENE_CHARACTER_COFFIN_BIKE = 43          /* the coffin bike parked in the San Miguel garage (sprite 2499, a sequence display) */
};

/* The first kind the model, palette and resource tables (SceneCharacter_GetModelId, ...) cover. */
#define SCENE_CHARACTER_FIRST_KIND SCENE_CHARACTER_ITEM_SHOP_CLERK

/* Height of the body's display point above its position (SceneCharacter_SetBodyHeight): lower
 * for children and for Trinity tied up on the ground, higher for the floating phantoms. */
enum {
    SCENE_CHARACTER_HEIGHT_LYING = 200,
    SCENE_CHARACTER_HEIGHT_CHILD = 240,
    SCENE_CHARACTER_HEIGHT_DEFAULT = 400,
    SCENE_CHARACTER_HEIGHT_FLOATING = 528
};

/* Palette banks Phantom Sabata's pulse motions blend between. */
enum {
    SCENE_CHARACTER_PULSE_BASE_BANK = 0x34,
    SCENE_CHARACTER_PULSE_BANK = 0x174,
    SCENE_CHARACTER_PULSE_ALTERNATE_BANK = 0x16F
};

/* Select a command state: restart the stage and the command timer and mark the command entered. */
static inline void SceneCharacter_SetCommandState(struct SceneActor *actor, u8 state)
{
    actor->stage = 0;
    actor->stageEntered = 0;
    actor->state = state;
    actor->ticks = 0;
    actor->commandEntered = 1;
}

/* Install a motion handler directly (bypassing requestedMotion) and restart its animation. */
static inline void SceneCharacter_StartMotion(struct SceneActor *actor,
                                              void (*handler)(void), u8 motion)
{
    actor->motion = motion;
    actor->motionCallback = (void (*)(void *, struct SceneActor *, u32))handler;
    actor->stateFrame = 0;
    actor->animationEntered = 1;
    actor->animationPhase = 0;
}

#endif
