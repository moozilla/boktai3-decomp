"""python3 tools/pilot/retake/pad.py ID N: append N neutral frames (each an input poll) to a kept take.

Writes build/pilot/ID/movie.padded.json. Used where the take ends on the frame that
changes rooms, so the closing review sees the new room with the player present (the
committed fireball recipe was padded the same way, by 40 neutral frames).
"""
import json, sys
ident, n = sys.argv[1], int(sys.argv[2])
src = f'build/pilot/{ident}/movie.json'
m = json.load(open(src))
start = len(m['movie'])
m['movie'] = m['movie'] + [0] * n
m['readFrames'] = m['readFrames'] + list(range(start, start + n))
m['frames'] = len(m['movie'])
json.dump(m, open(f'build/pilot/{ident}/movie.padded.json', 'w'))
print(ident, start, '->', len(m['movie']), 'frames')
