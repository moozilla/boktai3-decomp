# Finding the pass that removed a pre-call address

Tags: #compiler #matching #scope #tooling #hud #scripts #loan 08178C80 081BD6D8 081BD708 081BD854

The same r4/r5 swap in DarkLoan can start in **either** pass of common
subexpression elimination. For a C change that needs the field's address
across one call, check which other mentions of this address reach the
pass where the compiler substitutes it.

## Reproduce the second-pass case

Use the source of `src/ui/town/dark_loan.c` at 3b1f5b12fc in a private
copy. Insert the following before `DarkLoan_InitializeFromScript`.

```c
enum DarkLoanRatePolicy { DARK_LOAN_RATE_DEFAULT, DARK_LOAN_RATE_CLAMP };

static inline void DarkLoan_SetRate(struct DarkLoanScreen *panel, u32 rate, s16 policy)
{
    u16 *field;
    if (policy == DARK_LOAN_RATE_CLAMP) {
        field = &panel->rate;
        *field = rate;
        if (*field < 2)
            *field = 2;
        if (*field > 9)
            *field = 9;
    } else {
        panel->rate = rate;
        if (rate < 2 || rate > 9) {
            field = &panel->rate;
            *field = DarkLoan_GetDefaultRate();
        }
    }
}
```

Replace the body of the true arm of `if (Script_SeekToKeyword(0x52))`
with `DarkLoan_SetRate(panel, Script_GetValue(), DARK_LOAN_RATE_CLAMP);`.
In `DarkLoan_CreateHiddenDisplay`, delete the `rateField` declaration and
replace the grouping loop with
`DarkLoan_SetRate(panel, rate, DARK_LOAN_RATE_DEFAULT);`.
The script uses the low 16 bits before clamping. The other constructor
checks all 32 bits and asks the game for a rate if the input is outside
2 through 9.

```sh
SCOPE_STATS=1 SCOPE_REUSE=0 build/venv/bin/python tools/scope/scope.py \
    build/loan.c DarkLoan_CreateHiddenDisplay inverse
```

Script initialization matches. Hidden creation misses 13 instructions
with an unchanged instruction shape. A priority change alone fixes
the bytes. Investigate why the fallback address disappeared first.

1. The first store uses p47. The later call stores its result through
   p35, copied from p47. CSE1 sees both inlined policies before it
   removes the unused script arm. Its first path keeps p47. Its last
   path starts at position 52, after p35's first mention at 32 in the
   script arm. The last mention of p35 at 70 also exceeds p47's at 62.
   This makes p35 canonical. Check the **actual store** in the CSE and
   loop dumps to tell which choice survived.
2. By CSE2 the script arm has gone. Now both visits see p35 starting
   at 33 and ending at 36 inside paths ending at 37. The first store's
   address replaces the second. Flow deletes the copy and the field is
   global across a call again.
3. Replay the comparison in CSE2 alone. p35 becomes local across the
   call. Its r4 allocation lets p47 also take r4, moving the panel to
   r5. All 148 bytes match. The CSE1-only control still misses 13 bytes.
   In the [other input](scope-grouping_2026-12-12.md#locating-the-missing-copy-in-cse)
   the loss begins in CSE1 and both interventions are needed.

One way to falsify the explanation in ordinary C is to move the two
clamps into a separate `if (policy == DARK_LOAN_RATE_CLAMP)` after the
arms. This intentionally repeats the policy test. It leaves real loads
through p35 beyond the fallback path until CSE2, then drops them.
Both functions match. Treat this as a diagnostic control. Repeating
a test solely to prolong a variable is a poor source repair.

## Check identity before interpreting a replay

The debug copy instruction in this input is 105. In the plain build
it is 92. The related store moves from 110 to 96, a different shift.
The compiler can use other UIDs while emitting identical code.
`AGBCC_CSE_LOCATE=35:47:DarkLoan_CreateHiddenDisplay` writes all matching
visits into the allocation log without changing code generation.
Inverse verifies the draft bytes, one copy and store per trace, pass
and visit order, both pseudos, winners, lifetimes and path boundaries.
It permits a consistent one-position change in path starts. It then
replays `AGBCC_CSE_EXTEND=92:35:47:2:DarkLoan_CreateHiddenDisplay` on
the plain build and verifies both allocation and the target bytes.
An unconfirmed copy cannot support this explanation.

With product reuse off the command above took 0.46 seconds, one
diagnostic compile and five byte-only compiles. On 13 variants of this
same helper, six had this exact second-pass replay and a failed first-pass
control. Five only confirmed a generic split and two did not confirm
a split. The complete commands took 0.39 to 0.47 seconds each. These are
related source variants of one function. They do not measure a success
rate on new projects.

## A later path reverses the CSE1 choice

The three real inputs to the setter solve the problem in 18c244ecc4.
The HUD supplies a full-width number and requests a fallback when that
number is invalid. A script keyword supplies a halfword to clamp. A
missing keyword supplies the game's default directly. Rejecting an
invalid input, clamping the stored halfword and accepting a precomputed
default are separate jobs. No pointer acts as a status flag.

To reproduce the near miss, start with the source at that commit.

```sh
git show 18c244ecc4:src/ui/town/dark_loan.c > build/loan.c
```

In that copy, move the closing brace after `*field = rate;` to **after**
the script check. Leave the two callers alone. The near miss looks like this.

```c
    } else {
        field = &panel->rate;
        *field = rate;
        if (source == DARK_LOAN_RATE_SCRIPT) {
            if (*field < 2)
                *field = 2;
            if (*field > 9)
                *field = 9;
        }
    }
```

Run the same inverse command as above. It reports 13 changes and identifies
`*field = 9;` as the last store through p47. In both variants the script
still matches. Look at what happens inside the **HUD** constructor.

| Event | Nested script check | Check after the arms join |
| --- | --- | --- |
| First CSE1 visit at UID 75 | p47 ends at 75, outside path ending at 51 | p47 ends at 76, outside path ending at 51 |
| Next CSE1 visit | p47 ends inside path ending at 76, p36 wins | p47 still outside path ending at 55, p47 wins |
| Entry to CSE2 | Copy and last store gone | p47 lasts to 57, beyond both path ends at 37 |
| At allocation | p36 spans the call, panel takes r4 | p47 alone spans it as a local in r4, panel takes r5 |

These are positions in the diagnostic dumps. The plain build's second
CSE1 path ends at 51 in the exact source. For the failing input the path
ends agree between builds and the copy maps to UID 69. The last mention
is UID 117 in the diagnostic build and 101 in the plain build. An equal
difference between UIDs would be a bad assumption. The tool now verifies
a plain path trace on first-pass losses too. It declines the replay if
it cannot confirm the same decision.

On the near miss, extending p47 past the first-pass boundary alone leaves
13 differing bytes. CSE2 then sees the last reference at 36 inside its
path ending at 38. Extending only in CSE2 never reaches that copy.
Extending both decisions gives all 148 bytes. In source, put the script
check after the arms join so the compiler carries its real stores into
CSE2. The inlined HUD caller then drops those stores before allocation.
The script caller still uses them. A single early field initialization
or a full-width source selector leaves 13 differences. A common first
write followed by field setup in separate arms matches HUD but adds an
address copy in the script caller. Independent stock verification of
the accepted unit matches 5720 bytes at 081BC2BC.

Three whole command runs with product reuse off took 0.484, 0.456 and
0.453 seconds. Each needed one diagnostic compile and seven byte-only
compiles. On the earlier 13 variants this check found four same-pass
reversals plus one ordinary first-pass loss whose copy had moved from UID
138 to 126. All five now confirm an exact two-pass replay. Six still
confirm a second-pass loss and two still lack a confirmed split. Those
are explanations for related variants of one function. The source
repair was checked independently in both callers.

## The input a player can actually supply

The initial argument to the hidden display is a word in the ABI.
Following the caller changes how to test that statement. At 08178C80
`SceneHud_InitFromScript` reads `-O` into the **byte** at HUD offset
0x48E6. It passes that byte to the word parameter at 081BD854.
A rate of 65,538 is a poor example of an incoming HUD value. The
standalone constructor at 081BD708 takes `-R` through the script VM
and writes a halfword before clamping.

Try sunlight level 4. The default at 081BD6D8 is 11 minus the level,
limited to 2 through 9.

| Request | Stored rate | Reason |
| --- | ---: | --- |
| HUD `-O 1` | 7 | Invalid HUD rate asks for the default |
| Standalone `-R 1` | 2 | Clamp the low halfword to the minimum |
| Standalone, no `-R` | 7 | Use the default unchanged |
| Standalone `-R 12` | 9 | Clamp to the maximum |

A host check compiled the setter and default calculation from 02e5e5529f
with a minimal save and panel. For all 65,536 signed halfword sunlight
values it checked the default and every possible HUD byte. For the script
it checked every low halfword with upper halfwords 0, 1 and 0xffff.
All 17,039,360 cases agreed with the rules above. This tests arithmetic
at a call boundary. It does not assert that the shipped scripts or
sensor can produce every test value.

The checked-in setter still has a narrow source parameter and a
separate condition on the script clamp. This is a source-quality cost.
A single store through one pointer, inlining both policies separately
or using a full-width enum parameter all changed which address survives
the call. Directly writing both initial values matched if the address
was taken before the script store, but left duplicate assignments in
the two branches. The code keeps the stored halfword visible in the
script case. The constructor call in the HUD uses the shared prototype,
including the explicit conversion of the text address to a script PC.

The numerical positions in the earlier example refer to 18c244ecc4.
With the explicit null initializer and `storedRate` in 02e5e5529f,
the same nested-clamp experiment gives these diagnostic positions.

| CSE visit | Nested clamp | Separate script check |
| --- | --- | --- |
| First visit | Last 76, end 52, p31 wins | Last 77, end 52, p31 wins |
| Second visit | Last 76, end 77, p37 wins | Last 77, end 56, p31 wins |
| Next pass | Copy already gone | Last 58, end 38, p31 wins |

The same control changing only the first decision again leaves 13
different bytes. Replaying both choices matches all 148 bytes.
