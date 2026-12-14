"""Blind spots the 2026-12-13/14 reviews found in the linter and the census, each pinned with the
real example that escaped (notes/lint-gaps2_2026-12-14.md)."""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import concessions as c  # noqa: E402

try:
    import pycparser  # noqa: F401
    import readability as r  # noqa: E402
except ImportError:  # pragma: no cover
    r = None


def kinds(text, path=None):
    return [s.kind for s in c.sites(text, path) if not s.excused]


# include/bosses/ratatosk/ratatosk_facing.h as it was on 2026-12-14
RATATOSK_FACING = """\
#define RATATOSK_SET_FACING(actor_, heading_)                                                      \\
    do {                                                                                           \\
        __typeof__(actor_) facingActor = (actor_);                                                 \\
        s32 shifted;                                                                               \\
        u32 value;                                                                                 \\
        facingActor->base.body.direction = (heading_);                                             \\
        shifted = (facingActor->base.body.direction + 0x60) >> 6;                                  \\
        value = 3;                                                                                 \\
        value &= shifted;                                                                          \\
        facingActor->base.animationFacing4 = value;                                                \\
    } while (0)
"""
RATATOSK_INLINE = """\
static inline void Ratatosk_SetFacing(struct Ratatosk *actor, s32 heading)
{
    actor->base.body.direction = heading;
}
"""


class MacroSteering(unittest.TestCase):
    def test_ratatosk_set_facing_is_charged_at_each_use(self):
        notes = c._macro_notes({"include/ratatosk_facing.h": RATATOSK_FACING,
                                "include/ratatosk.h": RATATOSK_INLINE})
        self.assertIn("RATATOSK_SET_FACING", notes)
        self.assertIn("twin of a static inline", notes["RATATOSK_SET_FACING"])
        self.assertIn("literal-first", notes["RATATOSK_SET_FACING"])
        use = "void Ratatosk_UpdateTurnToSavedAngle(struct Ratatosk *p, s32 angle)\n{\n" \
              "    RATATOSK_SET_FACING(p, angle);\n}\n"
        found = c.macro_sites("src/bosses/ratatosk/x.c", use, index=notes)
        self.assertEqual([(s.line, s.kind) for s in found], [(3, "macro-steering")])

    def test_the_outer_do_while_alone_is_the_idiom(self):
        plain = "#define SET_TWO(p, a, b) do { (p)->x = (a); (p)->y = (b); } while (0)\n"
        self.assertEqual(c._macro_notes({"include/a.h": plain}), {})

    def test_a_nested_grouping_loop_and_a_parked_literal_count(self):
        body = ("#define STEP(p) do { u32 mask = 0x17; (p)->flags |= mask; "
                "do { (p)->a += 4; (p)->b++; } while (0); } while (0)\n")
        note = c._macro_notes({"include/a.h": body})["STEP"]
        self.assertIn("literal-local", note)
        self.assertIn("grouping-loop", note)

    def test_the_definition_line_is_not_a_use(self):
        notes = {"STEP": "STEP at include/a.h:1: literal-local"}
        self.assertEqual(c.macro_sites("include/a.h", "#define STEP(p) do { } while (0)\n", index=notes), [])


class AliasLocal(unittest.TestCase):
    # src/bosses/hresvelgr/Hresvelgr_UpdateFlinch.c
    FLINCH = """\
void Hresvelgr_UpdateFlinch(struct HresvelgrTravelActor *actor, s32 tick)
{
    struct HresvelgrTravelActor *self = actor;
    if (actor->base.actionChanged)
        Hresvelgr_StartMotionBurst(self);
    Hresvelgr_SetFlags(actor, 12);
    Hresvelgr_SetCosineScaledVelocity(self, 24, tick << 2);
}
"""

    def test_self_equals_actor(self):
        self.assertEqual(kinds(self.FLINCH), ["alias-local"])

    def test_a_copy_that_changes_or_replaces_the_parameter_is_ordinary(self):
        self.assertEqual(kinds(self.FLINCH.replace("Hresvelgr_SetFlags(actor, 12);", "self++;")), [])
        only_self = self.FLINCH.replace("(actor->base", "(self->base").replace("SetFlags(actor", "SetFlags(self")
        self.assertEqual(kinds(only_self), [])
        # a local of another type is a view, not an alias
        self.assertEqual(kinds(self.FLINCH.replace("    struct HresvelgrTravelActor *self",
                                                   "    struct Other *self")), [])


class LiteralFirst(unittest.TestCase):
    # src/scene/actor/control/Bat_ClearPursuit.c before the rv-read-scene review
    CLEAR_PURSUIT = """\
void Bat_ClearPursuit(struct ChaseActor *actor)
{
    {
        u16 *flags = &actor->base.motionFlags;
        u32 mask = ~0x100;
        mask &= *flags;
        *flags = mask;
    }
}
"""

    def test_bat_clear_pursuit(self):
        self.assertEqual(kinds(self.CLEAR_PURSUIT), ["literal-first"])

    def test_the_value_first_is_ordinary(self):
        self.assertEqual(kinds(self.CLEAR_PURSUIT.replace("u32 mask = ~0x100;\n        mask &= *flags;",
                                                          "u32 mask = *flags;\n        mask &= ~0x100;")), [])


@unittest.skipIf(r is None, "pycparser is not installed (run under build/venv)")
class ShedAToken(unittest.TestCase):
    TYPEDEFS = frozenset({"u8", "s8", "u16", "s16", "u32", "s32"})

    def facts(self, unit, name):
        ff = r.file_facts("src/x.c", unit, self.TYPEDEFS, {name})
        return {k: d for k, _, d in next(f for f in ff["functions"] if f["name"] == name)["casts"]}

    def test_bat_destroy_byte_local_offset_and_reused_mask(self):
        # src/scene/actor/control/bat_flight.c before the rv-read-scene review
        unit = """\
struct RoomActor { void *drawable; u32 placementFlags; u32 statusFlags; };
u32 Bat_Destroy(struct RoomActor *actor)
{
    u8 *drawable = actor->drawable;
    u32 mask;
    Anim_Remove(drawable + 0x20);
    Heap_Free(drawable);
    mask = 0x100;
    if (SceneActorChase_TestField(&actor->placementFlags, mask))
        Unregister(actor);
    mask = 0x2000000;
    if ((actor->statusFlags & mask) == 0)
        Remove(actor);
    return 0;
}
"""
        found = self.facts(unit, "Bat_Destroy")
        self.assertEqual(found.get("raw-offset"), "drawable (a member as bytes) + 0x20")
        self.assertEqual(found.get("parked-constant"), "mask holds only literals (2 assignments)")

    def test_trinity_talk_gesture_and_fall_from_sky(self):
        # src/npc/story_character/Trinity_TalkGesture.c and Trinity_FallFromSky.c before 919aaa24e2
        unit = """\
struct SceneActor { u8 animationPhase; u16 stateFrame; u16 flags; };
void Trinity_TalkGesture(void *context, struct SceneActor *p)
{
    s32 state;
    u16 mask;
    state = p->animationPhase;
    switch (state) {
        case 0:
            p->animationPhase++;
            p->stateFrame = state;
            break;
    }
    mask = 0x80 << 1;
    p->flags |= mask;
    {
        u16 mask = 0x80 << 3;
        p->flags |= mask;
    }
}
"""
        found = self.facts(unit, "Trinity_TalkGesture")
        self.assertEqual(found.get("case-value"), "state copied in case 0")
        self.assertIn("parked-constant", found)

    def test_a_flag_read_by_a_condition_and_a_reassigned_case_variable_are_ordinary(self):
        unit = """\
struct S { u8 phase; u16 frame; };
void Ok(struct S *p)
{
    s32 state = p->phase;
    u32 found = 0;
    switch (state) {
        case 0:
            state = 5;
            p->frame = state;
            break;
    }
    if (p->frame)
        found = 1;
    if (found)
        Go(p);
}
"""
        self.assertEqual(self.facts(unit, "Ok"), {})

    def test_a_value_chosen_by_branches_is_a_selection(self):
        # PhantomSabata_FacingGesture: one assignment per case, one read
        unit = """\
struct S { u8 kind; };
void Pick(struct S *p)
{
    u32 anim;
    switch (p->kind) {
        case 0:
            anim = 3;
            break;
        default:
            anim = 4;
            break;
    }
    Play(p, anim);
}
"""
        self.assertEqual(self.facts(unit, "Pick"), {})


if __name__ == "__main__":
    unittest.main()
