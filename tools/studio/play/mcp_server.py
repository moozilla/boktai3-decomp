"""Drive a Studio game tab over local MCP stdio.

    build/venv/bin/python tools/studio/play/mcp_server.py
    build/venv/bin/python tools/studio/play/mcp_server.py call '{"action":"view"}'
    build/venv/bin/python tools/studio/play/mcp_server.py start [SAVE] | status | stop

The browser supplies all game data and screenshots. The transport exposes
named game operations only. Installing scripts can change the running game.
JavaScript mods run in a separate Wasm guest with game controls and JSON data.
The tools cannot run shell commands, browse arbitrary files or edit a battery save.

With no paired tab the first tool call opens one itself (agent_session.py):
Studio on STUDIO_PORT (default 8642, started if nothing answers) and a
headless Chrome tab on Play and edit, paired without a click. Set
STUDIO_AUTOSTART=0 to require a person's tab instead.
"""
import atexit
import http.client
import json
import os
from pathlib import Path
import sys

# STUDIO_SESSION moves the client key file, so a test server never takes over a real pairing.
SESSION = Path(os.environ.get("STUDIO_SESSION") or Path(__file__).resolve().parents[3] / "build/studio/play/session.json")
PROTOCOLS = ("2025-11-25", "2025-06-18", "2025-03-26", "2024-11-05")


def schema(props, required=()):
    return {"type": "object", "properties": props, "required": list(required), "additionalProperties": False}


def choice(*options):
    return {"type": "string", "enum": list(options)}


TEXT = {"type": "string"}
NUMBER = {"type": "integer"}
BOOL = {"type": "boolean"}
REF = {"type": "string", "description": "Actor ref from the latest view. Refresh it after a restore or checkpoint switch."}
STEP = schema({"keys": {"type": "string", "description": "A B Start Select Left Right Up Down L R. Combine with +, omit to wait."},
               "solar": {"type": "integer", "minimum": 0, "maximum": 255,
                         "description": "Raw sensor value. 0 is sunny and 255 is dark. Holds until changed."},
               "frames": {"type": "integer", "minimum": 1}}, ["frames"])
CHANGE = schema({"ref": REF, "path": TEXT, "value": NUMBER, "expect": NUMBER}, ["ref", "path", "value"])
CALL = schema({"name": TEXT, "nth": NUMBER}, ["name"])
PATH = {"type": "array", "items": CALL, "maxItems": 11}
STEPS = {"type": "array", "items": STEP, "minItems": 1, "maxItems": 128}
POINT = {"type": "array", "minItems": 2, "maxItems": 2, "items": NUMBER}
CUE = schema({"actor": TEXT, "at": NUMBER, "to": POINT, "over": NUMBER, "pose": TEXT,
              "visible": BOOL, "flip": BOOL, "remove": BOOL}, ["actor", "at"])
TOOLS = {
    "studio_session": ("Start, inspect, show or stop the game session without a person. start opens Studio and a "
                       "headless Play tab (optionally at a save such as 0070.sav) and pairs it. A person's paired tab "
                       "is used as is. prepare builds the browser port once (about 4 minutes). show replays the "
                       "current take in a visible window a person can watch and play, still paired. Any other tool "
                       "starts a session on first use.",
                       schema({"action": choice("status", "start", "show", "stop"), "save": TEXT,
                               "visible": BOOL, "prepare": BOOL, "fresh": BOOL}, ["action"]), "session"),
    "studio_course": ("Read one Coffin Bike layout and its trial scripts. IDs 2193..2213 odd and 2218. "
                      "Columns select 32-pixel terrain pages, events use 8-pixel cells.",
                      schema({"id": NUMBER}, ["id"]), "course"),
    "studio_equipment": ("Search accessories and effects, including unused ones. Provide outfit as IDs "
                         "[head,body,arms,feet], null for empty, to resolve set bonuses and get a ready-to-run "
                         "project for studio_try_project. Optional gear edits override the active draft, for "
                         "example {accessories:{'9':{effects:[{kind:60,amount:2},{kind:86,amount:0}]}}}.",
                         schema({"search": TEXT, "gear": {"type": "object"},
                                 "outfit": {"type": "array", "minItems": 4, "maxItems": 4,
                                            "items": {"type": ["integer", "null"]}}}), "equipment"),
    "studio_library": ("List local projects, playable chapters and available mGBA movies.",
                       schema({}), "library"),
    "studio_open_project": ("Open a key from studio_library. Pause at an input count (at) or, if the project "
                            "has a movie, a time in seconds. Use discard to replace an active trial.",
                            schema({"key": TEXT, "discard": BOOL, "at": {"type": "integer", "minimum": 0},
                                    "seconds": {"type": "number", "minimum": 0}}, ["key"]), "open_project"),
    "studio_try_project": ("Park the current game and open a version=1 project. Choose save, scripts=[{id,source}] "
                           "(new slots allowed), optional sprites=['cursor'] or custom art, backdrops, "
                           "songs, rewards=[{id,row,category,item}], scenes=[{entry,track,background,cast,cues}], texts=[{id,text}] "
                           "(append consecutive IDs starting at 9977), english='release' or 'revised' if imported, "
                           "gear or courses. Include startAt='save' for a story which visits a course later. "
                           "Steps with frames, keys and optional raw solar reproduce a take. Choose stepsFrom='power-on' with timing='cartridge' to measure sensor interrupts in mGBA, including solar on step one. Optional chapters=[{name,at}] use increasing input counts.",
                           schema({"project": {"type": "object"}, "discard": BOOL}, ["project"]), "try_project"),
    "studio_take": ("Pause and read actual play from power-on, even without an existing recording. Includes the "
                    "last 32 button or light changes by default, recent scene and player life changes, "
                    "and an id for studio_try_take. Boundaries at K start on input read K+1. Use first to page. "
                    "Set project to include a playable project with the current scripts, save name, buttons "
                    "and sunlight. Live RAM edits and JavaScript cannot be saved as inputs.",
                    schema({"first": NUMBER, "project": BOOL}), "take"),
    "studio_try_take": ("Park the paused checkpoint game and retry the inputs from studio_take. "
                        "With at and offset, change the length of the preceding hold before replaying. "
                        "Use until to hand back control after this many input reads of the new recording. "
                        "Defaults to the end. Check playback.different and studio_compare before relying on a result. "
                        "Use studio_return to get the parked game back. Cannot replace an active trial.",
                        schema({"id": TEXT, "at": NUMBER, "offset": NUMBER, "until": NUMBER}, ["id"]), "try_take"),
    "studio_retime": ("Read a recording's input boundaries. With at and offset, change the previous hold's length "
                      "to shift this input and everything later, then replay to the end. at counts input reads before "
                      "the change. Omit offset to inspect 64 boundaries starting at first. Adjusts chapter positions. "
                      "Keeps applied scripts and text. Restarting discards manual play and undo history.",
                      schema({"at": NUMBER, "offset": NUMBER, "first": NUMBER, "discard": BOOL}), "retime"),
    "studio_demonstrate": ("Play a project's recorded example using the game's input clock. Optional until is "
                           "the absolute read count in the example. Set fast for rapid playback. Keyboard "
                           "control interrupts. Check playback.different for input drift.",
                           schema({"fast": BOOL, "until": NUMBER}), "demonstrate"),
    "studio_try_course": ("Park the current game and test a project with version=1 and courses=[source]. "
                          "Optional scripts=[{id,source}] replaces trial launch overrides. Use studio_return with "
                          "discard after exporting. Later rides with discard replace the previous test only.",
                          schema({"project": {"type": "object"}, "discard": BOOL}, ["project"]), "try_course"),
    "studio_examples": ("Search recorded saves and room trials by C function, address or partial name. "
                        "Returns example keys, first calls by phase and optional mGBA agreement of the original run.",
                        schema({"search": TEXT, "save": TEXT, "scene": NUMBER, "phase": choice("load", "play"),
                                "first": NUMBER}, ["search"]), "examples"),
    "studio_record_example": ("Record an unedited local checkpoint for the C example index. Defaults to this save.",
                              schema({"save": TEXT}), "record_example"),
    "studio_example": ("Park the game and replay one studio_examples result, carrying any script edits. "
                       "See witness for field differences and direct calls. Use inside to follow a path of "
                       "children by name and one-based occurrence among same-name siblings. Use studio_return afterwards.",
                       schema({"name": TEXT, "key": TEXT, "phase": choice("load", "play"),
                               "inside": PATH, "discard": BOOL}, ["name", "key", "phase"]), "example"),
    "studio_watch": ("Play up to 3600 input frames (default 180 idle) until the named C call returns. "
                     "Supply name or a nested path of calls. Optional at is the absolute first frame to observe. "
                     "The result includes undo, argument words, named changes and direct child calls.",
                     schema({"name": TEXT, "path": dict(PATH, maxItems=12), "steps": STEPS, "at": NUMBER}), "watch"),
    "studio_follow": ("Run input steps, stopping on a change to a selected actor integer field that lasts to "
                      "a frame boundary. Inspect witness.transitions to find the active C calls. Default 180 idle frames.",
                      schema({"ref": REF, "field": TEXT, "steps": STEPS}, ["ref", "field"]), "follow"),
    "studio_rooms": ("Find rooms in the original game by place, object name, item, scene ID or kind "
                     "(enemy, switch, gate, item, crate, entrance, boss, ...). Includes conditional branches. "
                     "Pass movement to limit results to rooms with a recorded response to directional input from the test save."
                     " Pass arrivals for rooms with a stock arrival and a matching player placement. See routes. "
                     "Pass uses with a script ID for a path from each room. A path can include stored references "
                     "without running at entry. mapped indicates that room construction reaches this procedure.",
                     schema({"search": TEXT, "kind": TEXT, "first": NUMBER, "movement": BOOL, "arrivals": BOOL, "uses": NUMBER}), "rooms"),
    "studio_room": ("Read a room's actual construction scripts including any installed edits. Defaults to the "
                    "current scene. Shows literal fields, guards, shared owners and the last observed calls. "
                    "Use image for an optional map of the selected placements.",
                    schema({"scene": NUMBER, "kind": TEXT, "search": TEXT, "image": BOOL}), "room"),
    "studio_edit_room": ("Change a placement from studio_room by scene, procedure id and exact address. "
                         "Pass values such as {x:768,z:2048}. Preview first. Shared calls require allowShared. "
                         "Choose entrance to replay the checkpoint room or here to repeat your inputs, otherwise next.",
                         schema({"scene": NUMBER, "id": NUMBER, "address": NUMBER, "preview": BOOL,
                                 "values": {"type": "object", "minProperties": 1, "additionalProperties": NUMBER},
                                 "allowShared": BOOL, "when": choice("next", "entrance", "here")},
                                ["scene", "id", "address", "values"]), "edit_room"),
    "studio_redirect": ("Send a redirectable door or transition from studio_room to another room. Pass its scene, "
                         "id and address. Choose destination.scene and a numeric entrance and stage from the target's "
                         "routes in studio_rooms. Preview first. Use here to repeat your inputs. Story flags still apply.",
                         schema({"scene": NUMBER, "id": NUMBER, "address": NUMBER, "preview": BOOL,
                                 "destination": schema({"scene": NUMBER, "entrance": NUMBER, "stage": NUMBER},
                                                       ["scene", "entrance"]),
                                 "allowShared": BOOL, "when": choice("next", "entrance", "here")},
                                ["scene", "id", "address", "destination"]), "redirect"),
    "studio_stage": ("Try a room from a temporary copy of a checkpoint with your installed scripts. "
                     "Parks the current game until studio_return. Defaults to the present save and a known entrance. "
                     "Use studio_room for available starts. Use event for a direct event without an entrance. "
                     "The trial copy satisfies known original script conditions. "
                     "See trial.changes or set assist=false to keep unmodified story and flags.",
                     schema({"scene": NUMBER, "entrance": {"anyOf": [NUMBER, choice("event")]},
                             "save": TEXT, "discard": BOOL, "assist": BOOL}, ["scene"]), "stage"),
    "studio_return": ("Resume the parked game. Use keepScripts to bring back the trial's GCL edits, "
                      "or discard to abandon trial changes and kept frames.",
                      schema({"keepScripts": BOOL, "discard": BOOL}), "end_trial"),
    "studio_capture": ("Read the paused frame as a native GCL asset. Supply an unused 16-bit id and name. "
                       "With no cutout receive a 240x160 backdrop for project.backdrops. Supply a cutout "
                       "to get a sprite for project.sprites. Coordinates start at the upper left, up to "
                       "32x32. Top left color is transparent unless transparent=false. Optional frame guard.",
                       schema({"id": NUMBER, "name": TEXT, "frame": NUMBER, "cutout": schema(
                           {"x": NUMBER, "y": NUMBER, "width": NUMBER, "height": NUMBER,
                            "transparent": BOOL, "origin": {"type": "array", "items": NUMBER,
                                                            "minItems": 2, "maxItems": 2}},
                           ["x", "y", "width", "height"])}, ["id", "name"]), "capture"),
    "studio_direct": ("Read the cast, poses and timeline at a scene entry. Pass changes to direct the actors. "
                      "Use scene-relative ticks, pixel destinations [x,y] and durations in ticks. Omitted actions "
                      "stay as written. remove=true clears this actor's actions at that tick. "
                      "Set seek alone to jump to a tick. This replays inputs, then waits without buttons. "
                      "Send the read revision as expect. Preview first. Replays to the current frame and saves "
                      "an undo unless when=next. Only works for tracks compiled from project.scenes.",
                      schema({"entry": NUMBER, "seek": NUMBER, "changes": {"type": "array", "minItems": 1,
                              "maxItems": 128, "items": CUE}, "expect": TEXT, "preview": BOOL,
                              "when": choice("call", "next")}, ["entry"]), "direct"),
    "studio_lines": ("Inspect strings recently looked up by the game, including frame, caller where available, "
                     "current wording and Japanese. These are reads, some may be off screen. Optional search "
                     "finds text in the active bank. Use ids for specific records.",
                     schema({"search": TEXT, "ids": {"type": "array", "items": NUMBER, "maxItems": 96}}), "lines"),
    "studio_rewrite": ("Edit one text ID, retaining choices and calls. Pass the old text in expect. "
                       "Preview first. Use when=here to rewind before its most recent read and play back to "
                       "this frame, or next to change the next lookup. The game saves an undo frame. "
                       "New lines use a newline. Export with studio_export_ips.",
                       schema({"id": NUMBER, "text": TEXT, "expect": TEXT, "preview": BOOL,
                               "when": choice("here", "next")}, ["id", "text"]), "rewrite"),
    "studio_project": ("Read the active project, including GCL sources in edits. Send it back to studio_try_project with edits or override them with scripts. "
                       "Each entry has id and source. Save these locally for later use.",
                       schema({}), "project"),
    "studio_apply_scripts": ("Compile a group of procedures together. Each needs id and source, or id and "
                             "remove=true to revert an active edit. For when=call, replay the last use of "
                             "procedure from, or the earliest of the edits' most recent calls. "
                             "Preview first. One undo restores the group.",
                             schema({"edits": {"type": "array", "minItems": 1, "maxItems": 256,
                                     "items": schema({"id": NUMBER, "source": TEXT, "remove": BOOL}, ["id"])},
                                     "when": choice("next", "entrance", "here", "call"), "from": NUMBER, "preview": BOOL},
                                    ["edits"]), "apply_scripts"),
    "studio_scripts": ("List the recently executed procedure IDs and frames, active script edits and entrance replay availability.",
                       schema({}), "scripts"),
    "studio_rewards": ("List ordered pickup reads in recent and available tables, or pass id for rows and stock callers. For an ordered list, "
                       "supply start and count from a call to see what the current pickup flags allow. "
                       "This does not evaluate caller conditions. Use studio_links for current script sites.",
                       schema({"id": NUMBER, "start": NUMBER, "count": NUMBER, "spawnMode": NUMBER}), "rewards"),
    "studio_swap_reward": ("Change a pickup for every use of one table id and zero-based row. Give category and "
                           "item numbers from studio_rewards. Keep the existing pickup flag. Choose next or call "
                           "(supply the calling procedure as from to replay its inputs). Preview checks without "
                           "installing. Use expect to reject a stale category and item. Undo with studio_history restore.",
                           schema({"id": NUMBER, "row": NUMBER, "category": NUMBER, "item": NUMBER, "preview": BOOL,
                                   "when": choice("next", "call"), "from": NUMBER,
                                   "expect": schema({"category": NUMBER, "item": NUMBER}, ["category", "item"])},
                                  ["id", "row", "category", "item"]), "swap_reward"),
    "studio_links": ("Follow links across the installed scripts. For rewards get the script lines matching actual reads. For script give id (and optional line) to read its "
                     "operands. For procedure give id to find callers. For field give field name or storage, optional "
                     "index and optional id for procedure scope. For item use category (item, sword, accessory, lens, frame, photo, bike_part, doll, bike_course or "
                     "numeric) and item number. For text give text ID. For actor or native give key and optional "
                     "actor scene. Results are possible paths. Use dynamic for uncertain subscripts, first to page.",
                     schema({"kind": choice("script", "procedure", "item", "text", "field", "actor", "native", "rewards"),
                             "id": NUMBER, "line": NUMBER, "key": NUMBER, "scene": NUMBER, "category": {"anyOf": [TEXT, NUMBER]},
                             "item": NUMBER, "text": NUMBER, "field": TEXT, "index": NUMBER,
                             "first": NUMBER, "dynamic": BOOL}, ["kind"]), "links"),
    "studio_script": ("Read editable GCL and current variables. Use an actor's origin.chain and matching origin.sites "
                      "address to locate its creating statement. Include packets for the source map.",
                      schema({"id": NUMBER, "address": NUMBER, "packets": BOOL}, ["id"]), "script"),
    "studio_apply_script": ("Change a GCL procedure by replacing exactly one occurrence of find with replace "
                            "or sending complete source. Use preview to compile without changing the game. "
                            "Set when to entrance to replay the room, or here to repeat your inputs up to this frame. "
                            "Use when=call to rewind to the latest lookup and replay to this frame. Optional "
                            "from chooses a different lookup such as the parent procedure. Default next call. Keeps an undo frame.",
                            schema({"id": NUMBER, "source": TEXT, "find": TEXT, "replace": TEXT,
                                    "when": choice("next", "entrance", "here", "call"), "from": NUMBER, "preview": BOOL}, ["id"]), "apply_script"),
    "studio_revert_script": ("Return one procedure to its original code, optionally replaying the entrance.",
                             schema({"id": NUMBER, "when": choice("next", "entrance", "here", "call"), "from": NUMBER}, ["id"]), "revert_script"),
    "studio_c": ("Read a game C function (by name) or a src/ C file as the running game has it, including C edits "
                 "already applied in this game.",
                 schema({"name": TEXT, "file": TEXT}), "c_source"),
    "studio_apply_c": ("Change game C and run it in this game without a reload: give a function name (or a src/ file) and "
                       "either its complete new source or find/replace (find must occur once). Only the edited unit is "
                       "rebuilt; the running game swaps to the new code at the end of the current frame and continues "
                       "from that same frame, memory intact. Returns stage timings, matchesRom (tools/check.py: true "
                       "means decomp work that still matches, false a mod) and an undo frame. src/ is not changed. "
                       "A change to a struct, a global, a string or a signature needs a full reload and is refused. "
                       "preview builds and checks without swapping.",
                       schema({"name": TEXT, "file": TEXT, "source": TEXT, "find": TEXT, "replace": TEXT,
                               "preview": BOOL}), "apply_c"),
    "studio_revert_c": ("Undo C edits at the current frame: with no arguments swap back the code from before the last "
                        "studio_apply_c, or give a function name or file to drop just its edit. The game continues from "
                        "the same frame. Restoring an earlier frame (studio_history) also restores that frame's code.",
                        schema({"name": TEXT, "file": TEXT}), "revert_c"),
    "studio_export_c": ("Write the C edits of this game as a patch under build/studio/play/c-exports/. keep also writes "
                        "them into src/ and rechecks them against the ROM; only do that when asked to keep the change.",
                        schema({"keep": BOOL}), "export_c"),
    "studio_export_ips": ("Build an IPS from scripts, dialogue, art, courses and equipment. dataOnly excludes scripts. Use rewardsOnly or coursesOnly to export just reward or course edits. "
                          "For a release without staging, pass inPlace=[procedure IDs] to export only those "
                          "applied edits at their original addresses. Requires unchanged sizes, local counts and no new procedures. "
                          "Live actor field changes are transient and are excluded.",
                          schema({"rewardsOnly": BOOL, "coursesOnly": BOOL, "dataOnly": BOOL,
                                  "inPlace": {"type": "array", "items": NUMBER, "minItems": 1,
                                              "maxItems": 128, "uniqueItems": True}}), "export_ips"),
    "studio_compare": ("Pause and replay this take from boot in mGBA using the current script IPS. "
                       "Compare input, scene, player, HUD and random index at every read plus the final screen. "
                       "Live actor edits only affect the browser. Returns the mGBA screen and first discrepancy.",
                       schema({}), "compare"),
    "studio_mod": ("Read the active JavaScript mod, its state and whether the optional QuickJS runtime is ready. "
                    "Mods affect this port session only. Restore a saved frame to load that mod version.", schema({}), "mod"),
    "studio_install_mod": ("Install or update a reversible JavaScript mod. Source is the body of update(game, state, api, options), "
                           "run each input frame in a new QuickJS context. Inspect game.player, game.actors, game.life, "
                           "game.scene, game.age, game.keys and game.pressed (lowercase). Watch field paths by update name "
                           "or player. Use api.move(actor,x,z,y?), api.set(actor,path,value), api.press(key), "
                           "api.consume(key), api.note(text), api.ghost(actor,position,color,opacity), "
                           "api.tint(color,opacity) or api.sprite(rows,palette,x,y,opacity). State is a 16 KiB JSON object. "
                           "Use preview first. Installing saves a frame. Use play to resume and keepState to retain state.",
                           schema({"name": TEXT, "source": TEXT, "preview": BOOL, "keepState": BOOL, "play": BOOL,
                                   "options": {"type": "object"},
                                   "watch": {"type": "object", "additionalProperties": {"type": "array", "items": TEXT}}},
                                  ["source"]), "install_mod"),
    "studio_remove_mod": ("Stop the current JavaScript mod. Use history to undo changes to game state.",
                           schema({}), "remove_mod"),
    "studio_direction": ("Read the player's numbered marks and arrows on the paused game, with an annotated picture. "
                         "from and to use 240 by 160 screen pixels. An actor arrow proposes typed changes at "
                         "its current height, without writing. Use studio_edit with the returned changes and preview "
                         "before applying. A move does not test walkability or persist in the ROM. "
                         "For a permanent player start, pass entrancePreview to studio_place_player to check "
                         "the script and other affected rooms. Compare the actual arrival with the requested point. "
                         "Marks clear on play, edit, restore or disconnect.",
                         schema({"image": BOOL}), "direction"),
    "studio_view": ("See the paired game's screen, current room, player and selectable actors. Set all for every running task. "
                    "If marks are present use studio_direction for the player's numbered directions.",
                    schema({"all": BOOL, "image": BOOL}), "view"),
    "studio_checkpoints": ("Find a save by place, function name, scene or filename.",
                           schema({"search": TEXT}), "checkpoints"),
    "studio_open": ("Open a listed checkpoint and stop at its arrival. This restarts the tab. "
                    "Only discard kept frames with the player's permission.",
                    schema({"save": TEXT, "discard": BOOL}, ["save"]), "open"),
    "studio_play": ("Pause, hand back control with play, adjust sunlight (0–255) or step an exact input sequence. "
                    "Steps pause at the end. Use fast for silent playback. A person can interrupt with the keyboard.",
                    schema({"action": choice("pause", "play", "step", "sun"), "fast": BOOL, "level": NUMBER,
                            "steps": {"type": "array", "items": STEP, "minItems": 1, "maxItems": 128}}, ["action"]), None),
    "studio_history": ("List kept and recent frames, keep the current one by name, rewind by frame count "
                       "(5 samples per second), restore an id or forget a bookmark. Restore pauses and discards the later timeline.",
                       schema({"action": choice("history", "mark", "rewind", "restore", "forget"),
                               "name": TEXT, "id": NUMBER, "frames": NUMBER}, ["action"]), None),
    "studio_inspect": ("Find editable integer fields of a living actor. Filter by field name. Pages contain 80 entries, first is zero-based.",
                       schema({"ref": REF, "search": TEXT, "first": NUMBER}, ["ref"]), "inspect"),
    "studio_edit": ("Apply a batch of typed changes at one frame. expect guards against stale reads. "
                    "Use preview to see the plan. Changes pause and save one undo point. Step to redraw.",
                    schema({"changes": {"type": "array", "items": CHANGE, "minItems": 1, "maxItems": 64},
                            "preview": BOOL, "name": TEXT}, ["changes"]), "edit"),
    "studio_place_player": ("Make a traced player position permanent in this room's entrance script. "
                            "Use the player's ref. Omit x and z to use their current floor coordinates "
                            "after a drag or supply signed game coordinates. Preview first to see the GCL change. "
                            "Applying replays from Continue and saves an undo frame. Check spawn and final position separately.",
                            schema({"ref": REF, "x": NUMBER, "z": NUMBER, "preview": BOOL}, ["ref"]), "place_player"),
    "studio_move": ("Move an actor's feet to screen pixels x,y (240×160) or offset by dx,dy, keeping height. "
                    "Saves an undo point and pauses. Allow two frames to draw the result.",
                    schema({"ref": REF, "x": NUMBER, "y": NUMBER, "dx": NUMBER, "dy": NUMBER,
                            "preview": BOOL, "name": TEXT}, ["ref"]), "move"),
}


class NotPaired(ValueError):
    pass


def request(op, body):
    try:
        info = json.loads(SESSION.read_text())
        client = http.client.HTTPConnection("127.0.0.1", int(info["port"]), timeout=42)
        try:
            payload = json.dumps({"key": info["key"], **body}, allow_nan=False)
            client.request("POST", "/api/play/agent/" + op, payload, {"Content-Type": "application/json"})
            reply = client.getresponse()
            result = json.loads(reply.read(1024 * 1024))
        finally:
            client.close()
    except (OSError, KeyError, http.client.HTTPException, ValueError) as exc:
        raise NotPaired("Open Studio → Live → Play and edit, then click Connect agent, "
                        "or call studio_session with action start.") from exc
    if "error" in result:
        error = result["error"]
        if error.startswith(("No paired game", "Pairing expired")):
            raise NotPaired(error)
        raise ValueError(error)
    return result


def command(body):
    return request("call", {"command": body})


_session = None


def agent_session():
    global _session
    if _session is None:
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        from agent_session import Session
        _session = Session()
        atexit.register(_session.exit)
    return _session


def status():
    try:
        return request("status", {})
    except NotPaired as exc:
        return {"paired": False, "message": str(exc)}


def session_tool(arguments):
    action = arguments["action"]
    if action == "status":
        return status()
    session = agent_session()
    if action == "stop":
        try:
            request("release", {})
        except ValueError:
            pass
        return session.stop()
    if action == "show":
        # The take (save, inputs, script edits) replays in the window, as studio_try_take does.
        project = command({"action": "take", "project": True}).get("project")
        if not project:
            raise ValueError("This game has no take to hand over. Open a checkpoint first.")
        session.window(project.get("save") or "fresh")
        command({"action": "try_project", "project": project, "discard": True})
        played = command({"action": "demonstrate", "fast": True})
        session.close_browser(False)
        return {**status(), "browser": "visible", "inputs": played.get("recording"),
                "different": (played.get("playback") or {}).get("different"),
                "note": "A person can watch and play in the window. Live RAM edits and kept frames stay behind."}
    current = status()
    if current.get("paired") and not current.get("suspended") and not arguments.get("save") \
            and not arguments.get("fresh"):
        return {**current, "ready": True, "message": "Already paired. Use studio_view."}
    result = session.start(save=arguments.get("save"), visible=bool(arguments.get("visible")),
                           prepare=bool(arguments.get("prepare")), fresh=bool(arguments.get("fresh")))
    if result.get("ready"):
        command({"action": "pause"})
    return result


def forward(body):
    """Send a command, opening an agent-owned session first when nothing is paired."""
    try:
        return command(body)
    except NotPaired:
        if os.environ.get("STUDIO_AUTOSTART") == "0":
            raise
    started = session_tool({"action": "start"})
    if not started.get("ready"):
        raise ValueError(started.get("message", "Studio could not start a game"))
    return command(body)


def call_tool(name, arguments):
    if name not in TOOLS:
        raise ValueError("No such tool")
    _, spec, action = TOOLS[name]
    if not isinstance(arguments, dict) or set(arguments) - set(spec["properties"]):
        raise ValueError("Unexpected tool arguments")
    if not all(k in arguments for k in spec["required"]):
        raise ValueError("Required fields are " + ", ".join(spec["required"]))
    if action is None:
        action = arguments["action"]
        if action not in spec["properties"]["action"]["enum"]:
            raise ValueError("Unknown action")
    if action == "session":
        result = session_tool(arguments)
    else:
        result = forward({**arguments, "action": action})
    image = result.pop("image", None)
    blocks = [{"type": "text", "text": json.dumps(result, ensure_ascii=False, separators=(",", ":"))}]
    if image:
        blocks.append({"type": "image", "data": image, "mimeType": "image/png"})
    return {"content": blocks}


def handle(message):
    if not isinstance(message, dict) or message.get("jsonrpc") != "2.0" or not isinstance(message.get("method"), str):
        return error(None, -32600, "Expected a JSON-RPC request")
    if "id" not in message:
        return None
    request_id = message["id"]
    method = message["method"]
    params = message.get("params") or {}
    if not isinstance(params, dict):
        return error(request_id, -32602, "Expected named parameters")
    if method == "initialize":
        version = params.get("protocolVersion")
        result = {"protocolVersion": version if version in PROTOCOLS else PROTOCOLS[0],
                  "capabilities": {"tools": {}}, "serverInfo": {"name": "boktai-studio", "version": "1.0"}}
    elif method == "ping":
        result = {}
    elif method == "tools/list":
        result = {"tools": [{"name": name, "description": description, "inputSchema": inputs}
                            for name, (description, inputs, _) in TOOLS.items()]}
    elif method == "tools/call":
        try:
            result = call_tool(params.get("name"), params.get("arguments", {}))
        except (ValueError, TypeError) as exc:
            result = {"content": [{"type": "text", "text": str(exc)}], "isError": True}
    else:
        return error(request_id, -32601, "Method not found")
    return {"jsonrpc": "2.0", "id": request_id, "result": result}


def error(request_id, code, text):
    return {"jsonrpc": "2.0", "id": request_id, "error": {"code": code, "message": text}}


def main():
    if len(sys.argv) > 1:
        # Each CLI call is a new process: keep the headless tab for the next one.
        os.environ["STUDIO_KEEP_BROWSER"] = "1"
        try:
            if sys.argv[1] == "call" and len(sys.argv) == 3:
                print(json.dumps(forward(json.loads(sys.argv[2])), ensure_ascii=False))
            elif sys.argv[1] in ("start", "stop", "status") and len(sys.argv) <= 3:
                args = {"action": sys.argv[1], **({"save": sys.argv[2]} if len(sys.argv) == 3 else {})}
                print(json.dumps(session_tool(args), ensure_ascii=False))
            else:
                sys.exit(__doc__)
        except ValueError as exc:
            sys.exit(str(exc))
        return
    for line in sys.stdin:
        try:
            response = handle(json.loads(line))
        except (ValueError, RecursionError):
            response = error(None, -32700, "Invalid JSON")
        if response is not None:
            print(json.dumps(response, ensure_ascii=False), flush=True)


if __name__ == "__main__":
    main()
