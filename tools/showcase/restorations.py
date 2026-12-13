"""Play script repairs in Studio or build their small, separate IPS files.

Run python -m tools.showcase.restorations [--english] from the checkout.
The test projects never go into the release patches.
"""
import argparse
import hashlib
import json
from pathlib import Path

from tools.gclsubset import after_count, photos, project, rewards, sunbridge

ROOT = project.ROOT
OUT = ROOT / "build/restorations"
SHELF = ROOT / "build/studio/projects"
# A full rewording of copyrighted dialogue stays local, like the imported
# translation itself: put it in build/english/revisions/ to use it.
REVISION = ROOT / "build/english/revisions/after-count.json"


def conversations(*, revise=True):
    """Go from Continue to the house, talk twice and walk to the other resident.

    0015 is past the inferred transition (55). No edited save, extra room
    entry, injected movement or new dialogue. Only the four optional tests
    change the story. The alternate English reading uses the Text panel.
    """
    take = after_count.trial(fixed=True)
    take.update(title="When the Count withdrew", english="release")
    if revise and REVISION.is_file():
        take["texts"] = json.loads(REVISION.read_text(encoding="utf8"))
    # The short route ends with a tap of A and a wait for the first page.
    # Keep the walk and handle the entire conversation at reading speed.
    steps = take["steps"]
    del steps[-2:]

    def hold(keys, count):
        steps.append(dict(keys=keys, frames=count))

    def mark(name):
        take["chapters"].append(dict(name=name, at=sum(s["frames"] for s in steps)))

    def read(*delays):
        for i, delay in enumerate(delays):
            # A opens or advances the dialogue. A second tap reveals the
            # complete page. Leave more time for the opening animation.
            pause = 28 if i == 0 else 17
            hold("a", 4)
            hold("", pause)
            hold("a", 4)
            hold("", delay - pause - 8)

    read(135, 105, 235, 235, 205, 139, 120)     # 82..88
    hold("a", 4)
    hold("", 65)
    mark("Talk to her again")
    read(155, 96, 184, 171, 154, 141)          # 90..95
    hold("a", 4)
    hold("", 65)
    mark("Walk across the room")
    hold("down+right", 86)
    hold("", 8)
    hold("up+right", 6)
    hold("", 16)
    mark("Talk to the caretaker")
    read(139, 235, 213, 175, 242, 188, 244)    # 118..124
    mark("The caretaker's last line")
    return take


def cases(*, english=False):
    """Play the broken versions first. Apply a correction in Scripts and replay."""
    bridge = sunbridge.sensor_trial()
    bridge["title"] = "The Ancient Tree bridge"
    album = photos.trial()
    album.update(title="Kid and the two photos", ready=1400,
                 chapters=[dict(at=1930, name="Ask about photos")])
    if english:
        album.update(english="release")
    guardian = rewards.trial(doll=False)
    del guardian["rewards"]
    guardian.update(title="A photograph for a doll")
    potion = rewards.restore_trial()
    potion.update(title="The missing fourth reward")
    if english:
        guardian["english"] = potion["english"] = "release"
    result = {"sun-bridge": bridge, "two-photos": album, "prison-guardian": guardian, "fourth-reward": potion}
    if english:
        result["after-count"] = conversations()
    else:
        for speaker, label in [("girl", "the girl"), ("woman", "the caretaker")]:
            result["after-count-" + speaker] = dict(
                after_count.trial(speaker=speaker, fixed=True), title="After the Count — " + label)
    return result


def releases():
    """Only the changed operators or comparison operands. Never export a scene setup."""
    return {"sun-bridge": sunbridge.ips(), "two-photos": photos.ips(), "after-count": after_count.ips(),
            "fourth-reward": rewards.restore_ips()}


def save(file, data, replace):
    if file.is_symlink() or file.exists() and not replace and file.read_bytes() != data:
        raise ValueError(f"{file.name} already exists. Save a copy before using --replace")
    file.write_bytes(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--english", action="store_true", help="use the imported translation for dialogue trials")
    parser.add_argument("--replace", action="store_true", help="replace previously generated examples")
    args = parser.parse_args()
    if args.english and not (ROOT / "build/english/project.json").is_file():
        parser.error("Import the English patch with python -m tools.trans extract first")
    try:
        patches = releases()
        projects = cases(english=args.english)
        OUT.mkdir(exist_ok=True, parents=True)
        SHELF.mkdir(exist_ok=True, parents=True)
        for key, patch in patches.items():
            save(OUT / (key + ".ips"), patch, args.replace)
            print(f"{key}.ips  {len(patch)} bytes  {hashlib.sha256(patch).hexdigest()}")
        for key, take in projects.items():
            save(SHELF / (key + ".json"), (json.dumps(take, indent=2) + "\n").encode(), args.replace)
            print(f'{take["title"]}   /play?local={key}   needs {take["save"]}')
    except (OSError, ValueError) as e:
        parser.error(str(e))


if __name__ == "__main__":
    main()
