# Review rubric: would a person have written this?

The question for each function: **would a programmer write this function this way, and can a
reader see what the game is doing?** The target is readable C a person would write today, not a
guess at the 2005 source. Every function in the tree already compiles to the original
bytes; a match can still be C that nobody would write, shaped only to steer the compiler. The
reviewer reads the C (and the definition of a small `static inline` it calls, when needed) and
judges it as a reader. The reviewer does not run tools and does not see the linter's output.

## Verdicts

* `natural`: a person could well have written it. Unknown field names (`unk4C`) and generic
  names do not count against it.
* `minor`: reads as human except for one or two small oddities.
* `contrived`: clearly shaped for the compiler.

When unsure between two verdicts, choose the harsher one and say so in the evidence.

## Tags

* `parked-constant`: a local that only holds a literal (`u32 mask = 4;`, `zero`, `one`).
* `odd-helper`: a tiny helper whose name or parameter type belongs to another object or
  mechanism, or a helper that only wraps one operator on an untyped pointer.
* `flag-accessor`: a helper that takes a mask or a value as an argument only to apply one
  operator to one field (`ContactCollider_SetFlags(collider, 4)`,
  `Skeleton_TestMotionFlags(actor, 0x2000)`). A person writes the operator at the site:
  `collider->flags |= 4;`, `if (actor->motionFlags & 0x2000)`. One in an otherwise plain function
  is `minor`; several make it `contrived`. A cast chain that reaches the same field
  (`((struct CameraTracking *)&p->camera)->requests &= ~1`) is `cast-noise`, not a fix.
* `pointer-temp`: a pointer local to a single field where the field would be written directly.
* `value-reuse`: a variable known to be zero (or another value) stored instead of the constant.
* `cast-noise`: casts or raw offsets a person would not need with the right type.
* `control-flow`: goto, `do { } while (0)`, duplicated branches, inverted or split conditions
  with no purpose for the reader.
* `decl-order`: bare blocks or temporaries that exist only to order evaluation.
* `union-or-alias`: a union or second struct view of one object used to get another access
  width.
* `magic-numbers`: bare flag masks or state numbers where a named constant is expected. Alone,
  at most `minor`.
* `naming`: placeholder names, or names for the mechanism instead of the game. Alone, at most
  `minor`.

## Output

One row per function: path, function, verdict, tags, and for `minor` and `contrived` one
sentence of evidence quoting the code.

## Interim fudges

Where the plain form does not compile to the ROM's bytes after the function has been rewritten
whole, a fudge stays for now: it is still counted (the verdict does not improve), and the rewrite
log names it and the compiler decision behind it. Prefer, in order: restructure the function so
the need goes away; a named local for a value used more than once; the existing accessor left
as it is. Do not add new accessors, and never trade one for casts.

## Accepted as natural

Constructs a rewrite could not remove and that are argued to be the original's (each needs the
compiler decision named, as in `notes/naturalize-pilot_2026-11-27.md`): a pointer local
assigned in both branches where the ROM computes the address in one branch; a named flag
variable the ROM keeps in a register across a loop; two statements where one expression would
let the compiler fold a constant.

## Process: the blind verdict is the only one that counts

Calibration on 2026-11-28: the blind Sonnet reviewer agrees with itself on 90% of 48 rewritten
functions and with Opus on 88 to 94%, so one Sonnet pass is enough. Workers grade their own
rewrites too kindly: of 12 functions they logged `minor`, 7 read as contrived to blind
reviewers (for example a `u32 four = 4;` parked and reused as a value), and of 24 logged
`natural`, 18 held up.

* A worker's verdict in `notes/naturalize/*.tsv` is a note for the next reader. It is not
  progress and is never reported as progress.
* Progress is `notes/review/blind.tsv`: one row per function (path, function, verdict, tags,
  evidence, the commit judged), written only by a blind reviewer: a fresh agent that sees the
  function's C and this rubric, and not the linter, the worker logs, the commit message or the
  previous verdict.
* The queue is every function whose blind verdict is not `natural`. A function leaves the queue
  only when a blind reviewer, judging the committed result, says `natural`.
* After a rewrite lands, the function is judged again blind at the next integration. If it is
  still not `natural`, it stays queued with the reviewer's evidence attached for the next
  attempt (a stronger model, or a recorded fudge under "Interim fudges", which stays counted).
* Report: blind natural / minor / contrived counts for the tree, and how they moved.
