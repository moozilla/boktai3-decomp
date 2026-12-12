"""Original courses authored for the Studio editor. No extracted layouts."""

PRESETS = {
    "switchback": dict(
        name="Six Switches",
        brief="Take the lower lane first, then switch after each gate. Collect all 16 orbs and finish at rank S.",
        hint="Hold R and L to boost. Alternate Down and Up at the pairs of obstacles.",
    )
}


def switchback():
    # Six alternating gates, 24 columns apart. The first 25 columns pass
    # during launch. Let the player see each surface before they must steer.
    width = 180
    columns = [i % 6 for i in range(width-6)] + [22, 0, 1, 2, 3, 4]
    events = []

    def strip(start, first, width):
        columns[start:start+width] = [first] + [first+1]*(width-2) + [first+2]

    def place(col, row, kind):
        events.append(dict(x=col*4, y=row, kind=kind))

    strip(6, 19, 6)
    strip(17, 30, 6)
    # (obstacle column, surface, crossing orb, gate obstacle)
    gates = ((42, 33, 32, 4), (66, 19, 59, 1), (90, 24, 83, 4),
             (114, 30, 102, 1), (138, 24, 131, 1), (162, 30, 155, 4))
    for i, (x, first, orb, obstacle) in enumerate(gates):
        lower = i % 2 == 0
        strip(x-5, first, 10)
        place(orb, 16, 2)
        place(x-1, 19 if lower else 13, 2)
        place(x, 14 if lower else 19, obstacle)
        place(x+2, 15 if lower else 20, 0)
        if i in (1, 2, 4, 5):
            place(x+4, 19 if lower else 13, 3)
    columns[49:52] = [11, 12, 13]
    columns[71:76] = [6, 7, 8, 9, 10]
    columns[96:101] = [14, 15, 16, 17, 18]
    columns[119:122] = [11, 12, 13]
    columns[144:149] = [6, 7, 8, 9, 10]
    return dict(id=2193, columns=columns, events=events, target=2800)
