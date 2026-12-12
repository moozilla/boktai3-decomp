# Field Lab

Field Lab follows one byte through the Boktai 3 C source. It joins declared layouts to typed member expressions, shows the source sites that connect different record views, and ranks opaque spans worth investigating. It runs locally. No ROM, emulator, web server or full project build is required.

**Treat a proposed relationship as a question.** Clang supplies the byte coordinates. An overlapping member, a call site or a cast does not establish agbcc layout, object identity, lifetime or runtime behavior. The Coverage tab lists syntax failures and independent offset checks. Verify important findings with the project’s matching and layout tools.

## Build the local explorer

From the repository root, use the project Python environment and a matching pair of libclang and Python bindings. The scanner checks for `clang.cindex.Cursor.binary_operator`. LLVM 22 was used during development. It searches `FIELDLAB_LLVM` first, then common Homebrew LLVM prefixes, then the active Python import path. The catalog reader and HTML packager use only the Python standard library.

```sh
nice -n 18 build/venv/bin/python tools/fieldlab build
```

Open `build/fieldlab/index.html` in a modern browser with gzip `DecompressionStream` support. The HTML embeds the compressed index, styles and JavaScript. Source links open the corresponding line at the scanned Git revision if the checkout has a GitHub origin. Clicking a link is optional. The interface itself loads offline.

| Build option | Purpose |
| --- | --- |
| `--out DIR` | Write observations, JSON and HTML together under DIR. |
| `--root PATH` | Scan a different project root. |
| `--port FILE` | Supply a port agent `types.json`. The default is `build/port/agent/types.json` when available. |
| `--source-url URL` | Set a public HTTPS source base ending at the revision, without credentials or query parameters. |
| `--reuse` | Refresh the catalog and HTML from a completed scan. Checks the scanner format, flags, file list and SHA-256 digest of every source input. |
| `--html-only` | Repackage an existing catalog with this version’s viewer. Does not scan sources. |

Field Lab catalog version 4 preserves witness endpoints, corrects portable bitfield coordinates and excludes bitfields from ranking. Rebuild a version 2 or 3 catalog with `build --reuse` if its format 3 observations are available. Older observation formats require a fresh scan. The CLI and viewer reject stale versions.

The single-worker scan parses `src/**/*.c`, then uncovered headers under `include/`. The manifest also checks headers under `src/`. It writes `observations.ndjson` and verifies the source manifest before writing `catalog.json`. Keep the generated files local. They contain source excerpts and may include a remote-derived source URL. A dirty worktree can differ from the linked Git revision. Rebuild after changing source, modifying scanner code or changing compiler bindings. `FIELDLAB_STOP` can name a marker file to check between translation units.

## Investigate a field

The default example compares `SabataActorState.animationPhase` and `SabataAttackActor.reached` at `+0x4E2`. Click the surrounding bytes to inspect neighboring members. Use the arrow keys to move one byte, or press `/` to search. The comparison menu accepts a different exact tag. When two private declarations share a name, choose by file and line. Without a source connection the viewer labels the result as a manual offset comparison.

The two RAM address examples below require port metadata. Supply `--port FILE` when building if the default `types.json` is absent. ROM function addresses come from `PROGRESS.json`.

| Try this search | What to examine |
| --- | --- |
| `SabataActorState+0x4E2` | Compare the two declarations, writes and a read of this byte. Follow the call into `Sabata_TakeReachedTarget` and check both source sites. |
| `ChaseActor.base.tracking.flags` | Follow by-value ownership through three declarations. The final references belong to the declaring type. The outer instance can vary. |
| `ActorPaletteFade.channels[1]` | Check the row stride in a two-dimensional halfword matrix. A partial subscript selects the first byte of that row. |
| `PaletteResource.banks[1][0]` | Validate multiple subscripts. Each index is bounds-checked separately. |
| `Task4E01Params.turnSpeed` | Compare byte 7, local bit 0, width 8 with the port record. The raw port stores a word base of 4 bytes and a displacement of 24 bits. |
| `02000598` | Inspect a RAM pointer slot separately from the layout of its target. |
| `0300543E` | Compare alternate inline views of `gSunClock` at byte `+0x0E`. Investigate the phase, state and mode tests separately. |
| `0817E6E0` | Look up a function in the ROM ranges from `PROGRESS.json` and follow a touched member. |
| `unknown`, `padding` or `0x4E2` | List opaque declarations, padding declarations or members beginning at a specific offset. |

The byte strip uses one column per byte. A striped cell marks an opaque declaration or missing member. Each source expression links to its line. Read and write filters both include modifications. Address-taking and array decay form a separate category. **Uses of an array are grouped by declared field**, even when the search selects a particular element. A path stops at a pointer. Look up its target separately.

The call panel pairs a connection with typed member uses in the caller and callee. The nearest caller line is selected by source distance. The caller and callee must reference their respective declared types. Nested declarations do not establish that correspondence. Control flow, pointer identity and execution order still need checking. Each witness retains its two declaration sites. Prototype and global pairs identify declaration order only. A pointer depth of zero denotes inline storage. The explorer labels pairs supported only by declarations. A separate list shows other fields of the same declaring record used in those functions. Copy findings produces a Markdown brief with revision, declarations, witness locations and up to 40 direct references.

## Query from the command line

```sh
build/venv/bin/python tools/fieldlab find 'SabataActorState+0x4E2' --compare SabataAttackActor
build/venv/bin/python tools/fieldlab find 'ChaseActor.base.tracking.flags' --mode write
build/venv/bin/python tools/fieldlab find 'ActorPaletteFade.channels[1][0]' --json
# Requires a catalog built with port metadata
build/venv/bin/python tools/fieldlab find 02000598
build/venv/bin/python tools/fieldlab find 0817E6E0 --limit 20
build/venv/bin/python tools/fieldlab leads SceneActor --kind gap --limit 12
build/venv/bin/python tools/fieldlab leads Sabata --kind names --json
```

Use `--catalog DIR/catalog.json` for a different output directory. `--limit` bounds results and displayed accesses. `--mode` accepts `read`, `write`, `modify` or `address`. `--compare` takes a second exact record tag for a byte or field lookup. JSON output includes source excerpts, locations, source links where available, counts, declarations, direct relationships and examples of members used by the same functions. A query with no match exits with status 1.

Offsets accept decimal or `0x`-prefixed hexadecimal. Eight-digit GBA RAM or ROM addresses beginning with `02`, `03`, `08` or `09` also work without a prefix. A bare small offset lists fields starting there. A record plus offset includes every member spanning that byte, including union alternatives. Search uses record tags and field spellings, with case-insensitive matching. The CLI prefers exact names before fragments. Arrays require brackets for each dimension before descending into an element’s fields.

## How evidence is formed

* **Identity** comes from a declaration’s relative path, line and column. Repeated private tags remain distinct. Anonymous by-value members can promote their fields. A shared header pointer cannot pick a private source definition based on scan order.
* **Direct observations** come from a syntax-only ARM7TDMI Clang parse of C source. A member assignment writes, compound updates modify, and an explicit address or array decay forms an address. A pointer read to reach another member remains a read. A nested inline base is a path. Size-only expressions do not count. A macro may fold several uses into a single source position.
* **Source connections** come from pointer conversions, differing declarations of a global, and call or prototype slots compared with a unique external function definition. Common names and byte positions never create a connection by themselves. A source link may reflect a generic base type, an intentional overlay or a provisional local declaration.
* **Candidates** require a direct connection. A named, read or written member must fit inside an opaque declaration, or two directly referenced names must cover the same span. Bitfields stay out of the candidate list and the matching coordinates that contribute points, including byte-aligned bitfields. An address-only candidate cannot supply a named value observation.
* **Priority** adds 8 for an opaque span, 4 for exact extent and 3 when the named candidate has both reads and writes. Non-generic shared names at the same offset and width contribute up to 6, witness count up to 4, and the floor of log₂(1 + reference count) up to 4. This orders the queue. The score has no probabilistic interpretation.
* **Independent checks** compare shared header tags with optional portable DWARF-derived metadata by record size and named member coordinates. For a bitfield, `port/agent/gametypes.py` stores a byte offset to the enclosing word and a bit displacement. Field Lab computes `divmod(off * 8 + bit, 8)` to obtain the containing byte and local bit. It compares both coordinates and the width. Missing or malformed coordinates make the check partial unless another mismatch is known. Equal coordinates leave signedness, member types, ordinary field widths and aliasing unverified. Different snapshot revisions can also explain differences. A RAM lookup uses the declared span of an inline object, or four bytes per pointer slot. A symbol without an indexed layout is available at its base address only.

## Limitations and complementary tools

Clang’s ARM layout can diverge from agbcc. For example, `PlayerCueTimers` can end at `0x52E` while the project’s size assertion expects `0x530`. Field Lab skips translation units with syntax errors and exposes the first diagnostic per skipped file. It never disables size checks. Field counts summarize accepted source expressions and omit indirect writes, runtime reachability, raw offset arithmetic and unparsed units. Source excerpts stop at 230 characters.

Use `tools/struct_views.py` to probe target layouts, `tools/struct_evidence.py` and `tools/structfamilies.py` to pursue additional type and family evidence, and the existing Studio for wider source navigation. Any proposed C changes still need the usual stock project checks.

## Tests

```sh
build/venv/bin/python -m unittest discover -s tools/fieldlab/tests -v
```

Tests use disposable synthetic sources. Compiler-backed tests use the same LLVM dependency as scanning. The suite covers bitfield normalization and scoring exclusions, multidimensional row stride, array decay, promoted members, included declarations and statements, private tag identity in reversed file order, pointer storage, ambiguous comparisons, source roles, unrelated layouts, stale manifests, ranking and the HTML payload round trip.
