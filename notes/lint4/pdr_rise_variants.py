#!/usr/bin/env python3
"""lint4: return-free restructures of PileDriverRig_TickRise (run from the repo root).

Writes notes/lint4/pdr/rise_*.c from rise_plain.c; score with
notes/lint4/try.sh PileDriverRig_TickRise notes/lint4/pdr/rise_*.c
"""
base = open('notes/lint4/pdr/rise_plain.c').read()
head, body = base.split('    if ((u16)frame > 15) {', 1)
WANDER = '''PileDriverRig_RandomizeMovement(rig);
            rig->speed = 448;
            rig->verticalStep = 96;
            PileDriverRig_SetState(rig, 3);'''
variants = {
    'rise_lowfirst.c': head + '''    if ((u16)frame <= 15) {
        if ((u16)frame > 7)
            rig->position.y += 256 - ((*counter - 8) << 4);
        else
            rig->position.y += (*counter + 1) << 5;
        return;
    }
    rig->position.y += 128;
    if (parent->paletteMode != 0 && parent->activeCount != 0) {
        PileDriverRig_SetState(rig, 2);
        return;
    }
    ''' + WANDER + '''
}
''',
    'rise_elseif.c': head + '''    if ((u16)frame > 15) {
        rig->position.y += 128;
        if (parent->paletteMode != 0 && parent->activeCount != 0)
            PileDriverRig_SetState(rig, 2);
        else {
            ''' + WANDER + '''
        }
    } else if ((u16)frame > 7)
        rig->position.y += 256 - ((*counter - 8) << 4);
    else
        rig->position.y += (*counter + 1) << 5;
}
''',
    'rise_lowfirst_else.c': head + '''    if ((u16)frame <= 15) {
        if ((u16)frame > 7)
            rig->position.y += 256 - ((*counter - 8) << 4);
        else
            rig->position.y += (*counter + 1) << 5;
    } else {
        rig->position.y += 128;
        if (parent->paletteMode != 0 && parent->activeCount != 0)
            PileDriverRig_SetState(rig, 2);
        else {
            ''' + WANDER + '''
        }
    }
}
''',
    'rise_switch.c': head + '''    switch ((u16)frame > 15) {
    case 1:
        rig->position.y += 128;
        if (parent->paletteMode != 0 && parent->activeCount != 0) {
            PileDriverRig_SetState(rig, 2);
            break;
        }
        ''' + WANDER + '''
        break;
    default:
        if ((u16)frame > 7)
            rig->position.y += 256 - ((*counter - 8) << 4);
        else
            rig->position.y += (*counter + 1) << 5;
    }
}
''',
    # the rise offset as the inline the rig would share with a descent
    'rise_ternary.c': head + '''    if ((u16)frame > 15) {
        rig->position.y += 128;
        if (parent->paletteMode != 0 && parent->activeCount != 0) {
            PileDriverRig_SetState(rig, 2);
            return;
        }
        ''' + WANDER + '''
        return;
    }
    rig->position.y += (u16)frame > 7 ? 256 - ((*counter - 8) << 4) : (*counter + 1) << 5;
}
''',
}
for k, v in variants.items():
    open('notes/lint4/pdr/' + k, 'w').write(v)
