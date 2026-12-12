"""Identify private stage callbacks by their actual registration sites.

A stored ref is not a call. Restrict this pass to parameters with a reviewed
callback contract. For instance, the final 1155 argument reaches the
actor through 8796 and Actor_InitBehaviorFromScript, not a direct call.
A common continue script, different roles in a single branch or a dynamic
switch number is insufficient evidence of a private event identity.
"""
from collections import defaultdict


# Each substitution is a named integer parameter of that registration call.
# Reject dynamic and ambiguous values instead of falling back to a serial ID.
_CONTRACTS = {}


def _accept(helpers, **roles):
    for helper in helpers:
        _CONTRACTS.setdefault(helper, {}).update(roles)


_accept([910, 925], proc="entrance_{entrance}_finish")
_accept([911, 912, 913, 915, 916, 918, 920, 922, 4970], on_finish="entrance_{entrance}_finish")
_accept([912, 913, 916, 918], on_start="entrance_{entrance}_start")
_accept([4959], on_arrival="entrance_{entrance}_finish")
_accept([919, 920], on_door="warp_{entrance}_destination")
_accept([961], destination="warp_{entrance}_destination")
_accept([936, 938, 942, 943, 950], before_load="before_door_load", before_arrival="before_arrival")
_accept([946], open_script="unlock_exit")
_accept([956], proc="on_continue")
_accept([1030, 1031, 1771], start_proc="directional_interaction")
_accept([1061], on_contact="object_contact")
_accept([1062], on_enter="block_on_target", on_leave="block_off_target", gate_callback="block_gate")
_accept([4942], on_enter="block_path_{path}_point_{point}_enter", on_leave="block_path_{path}_point_{point}_leave")
_accept([1079, 1080], on_trigger="floor_trap_trigger")
_accept([1083, 1084, 1087], on_press="switch_{switch_no}_press", on_release="switch_{switch_no}_release")
_accept([1165, 1166], pressed_handler="switch_{switch_no}_press", released_handler="switch_{switch_no}_release")
_accept([1089, 1090], on_complete="hit_switch_complete")
_accept([1091], on_break="break_barrier")
_accept([1110, 1111], on_resume="resume_platform")
_accept([1119], proc="on_pickup")
_accept([1128, 1131, 1132], proc="on_table_pickup")
_accept([1144], on_start="defeat_event_start", reveal="defeat_event_reveal", on_clear="defeat_event_clear")
_accept([1155], proc="talk_to_character_{id}")
_accept([8796], talk_proc="talk_to_character_{id}")
_accept([1156], talk_proc="ghost_dialogue")
_accept([1158, 5572], on_interact="action_prompt")
_accept([4948], on_interact="skeleton_dialogue")
_accept([1172, 1173], script="light_{argument}_changed")
_accept([1174, 3275], script="candle_{switch_no}_changed")
_accept([1184], on_unlock="unlock_door_{id}")
_accept([1224, 1225, 1226, 4963, 4964], on_toggle="crate_toggle")
_accept([1526, 1529], on_reveal="vorn_reveal", on_defeat="vorn_defeat")


def _hooks(call, procs):
    t = call["target"]
    if t not in _CONTRACTS or not procs.get(t, {}).get("verified"):
        return
    labels = procs[t]["args"]
    constants = {labels[i]: value for i, (kind, value) in enumerate(call["args"], 1)
                 if i in labels and kind == "number" and 0 <= value < 32768}
    for position, (kind, target) in enumerate(call["args"], 1):
        if kind != "ref" or position not in labels:
            continue
        slot = labels[position]
        pattern = _CONTRACTS[t].get(slot)
        if pattern:
            try:
                role = pattern.format_map(constants)
            except KeyError:
                continue
            yield target, role, slot


def bind_events(rows, procs, associations, parents, entries, bind):
    """Bind only if every external use agrees on the stage and role."""
    candidates = defaultdict(list)
    roles = defaultdict(set)
    for pid, assoc in associations.items():
        owner = assoc["stageOwner"]
        if assoc["stageShared"] or owner not in entries:
            continue
        key, = assoc["stageKeys"]
        for call in rows[pid]["calls"]:
            for child, role, slot in _hooks(call, procs):
                # Count even a shared or already named callback when ruling
                # out two different handlers for one role in the same room.
                roles[key, role].add(child)
                if child in entries or child in associations or child == pid:
                    continue
                candidates[child].append(dict(id=pid, offset=call["offset"], helper=call["target"],
                                              argument=slot, role=role, key=key))
    for child, sites in sorted(candidates.items()):
        first = sites[0]
        role, key = first["role"], first["key"]
        if len(roles[key, role]) != 1 or any((s["role"], s["key"]) != (role, key) for s in sites):
            continue
        callers = parents[child] - {child}
        if len(sites) != sum(rows[c]["mentions"].get(str(child), 0) for c in callers):
            continue
        owner = associations[first["id"]]
        t = first["helper"]
        proof = (f"{key} scene {owner['stageOwner']}. {first['id']}+0x{first['offset']:x} passes "
                 f"ref({child}) as {first['argument']} to {t} {procs[t]['name']}. "
                 f"All {len(sites)} external registrations agree on {role}")
        associations[child] = dict(owner, stageRole=role, eventSites=sites)
        bind(child, key + "_" + role, proof)
