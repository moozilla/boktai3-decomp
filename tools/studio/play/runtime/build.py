"""Stage the optional QuickJS browser modules under build/ from a pinned lockfile."""
from pathlib import Path
import shutil
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
OUT = ROOT / "build/studio/play/js"
MODULES = {
    "core": "quickjs-emscripten-core",
    "browser": "@jitl/quickjs-singlefile-browser-release-sync",
    "ffi": "@jitl/quickjs-ffi-types",
}


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT.parent, prefix="npm-") as temp:
        work = Path(temp)
        for name in ("package.json", "package-lock.json"):
            shutil.copyfile(HERE / name, work / name)
        subprocess.run(["npm", "ci", "--ignore-scripts", "--no-audit", "--no-fund"],
                       cwd=work, check=True, timeout=120)
        for folder, package in MODULES.items():
            # Workers have no import maps. The pinned core has one external
            # dependency. Keep the browser and embedded Wasm files verbatim.
            dist = work / "node_modules" / package / "dist"
            dest = OUT / folder
            dest.mkdir(exist_ok=True)
            for src in dist.glob("*.mjs"):
                data = src.read_bytes()
                if folder == "core":
                    data = data.replace(b'"@jitl/quickjs-ffi-types"', b'"../ffi/index.mjs"')
                (dest / src.name).write_bytes(data)
            if not (dest / "index.mjs").is_file():
                raise RuntimeError(f"Missing browser module for {package}")
    shutil.copyfile(HERE / "entry.mjs", OUT / "entry.mjs")
    print("Studio JavaScript is ready. Open a new Play and edit tab.")


if __name__ == "__main__":
    build()
