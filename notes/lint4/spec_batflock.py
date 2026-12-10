FILE = "src/effects/bat_flock.c"
FUNC = "BatFlockBat_Wander"
LOOPS = """        do {
            do {
                do {
                    do {
                        table = gRandomTable;
                    } while (0);
                } while (0);
            } while (0);
        } while (0);
"""
PLAIN = (LOOPS, "        table = gRandomTable;\n")
SPEED = ("p->speed = (randomValue() & 3) + 4;", "p->speed = (randomWith(table) & 3) + 4;")
UNION = [("    const u16 *table;\n\n    if (p->active) {\n        p->active = 0;",
           "    if (p->active) {\n        union RandomTableView table;\n\n        p->active = 0;"),
          (LOOPS, "        table.samples = gRandomTable;\n"),
          ("randomByte(table)", "randomByte(table.samples)"),
          ("64 - (randomWith(table)", "64 - (randomWith(table.samples)"),
          ("64 + (randomWith(table)", "64 + (randomWith(table.samples)")]
UNION_INIT = [("    const u16 *table;\n\n    if (p->active) {\n        p->active = 0;\n        p->heading = p->direction =\n            Math_Atan2(p->target.x - p->position.x, p->target.z - p->position.z);\n" + LOOPS,
               "    if (p->active) {\n        union RandomTableView table;\n\n        p->active = 0;\n        p->heading = p->direction =\n            Math_Atan2(p->target.x - p->position.x, p->target.z - p->position.z);\n        table.samples = gRandomTable;\n")] + UNION[2:]
V = {
    # the sibling idiom of this file (BatFlockBats_StartLaunch / StartActorChase): a table view union
    "union": UNION,
    "union_init_top": [("    const u16 *table;\n\n    if (p->active) {",
                        "    if (p->active) {\n        union RandomTableView table = {gRandomTable};\n")]
                      + [(LOOPS, "")] + UNION[2:],
    "plain": [PLAIN],
    "speed_table": [PLAIN, SPEED],
    # the table read before the heading is computed (siblings set it after)
    "table_first": [PLAIN, ("        p->active = 0;\n        p->heading = p->direction",
                            "        p->active = 0;\n        table = gRandomTable;\n        p->heading = p->direction"),
                    ("        table = gRandomTable;\n        if (randomByte", "        if (randomByte")],
    "table_first_speed": [PLAIN, SPEED, ("        p->active = 0;\n        p->heading = p->direction",
                            "        p->active = 0;\n        table = gRandomTable;\n        p->heading = p->direction"),
                    ("        table = gRandomTable;\n        if (randomByte", "        if (randomByte")],
    # one turn computed, then applied (the arms differ only in the sign)
    "turn_ternary": [PLAIN, ("""        if (randomByte(table) <= 127)
            p->heading += 64 - (randomWith(table) & 63);
        else
            p->heading += 64 + (randomWith(table) & 63);""",
                             """        p->heading += randomByte(table) <= 127 ? 64 - (randomWith(table) & 63)
                                               : 64 + (randomWith(table) & 63);""")],
}
