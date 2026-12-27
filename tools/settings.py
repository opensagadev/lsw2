"""What `make init` found out about this game: config/game.json, for the scripts beside this one.

    name        the short name of the project; also what `// TODO NAME 0x...` comments start with
    title       the game's full name
    exe         the file name of the original in res/orig/
    repository  owner/name on GitHub, or empty
    compiler    what built the original: a name in tools/decomp-tools/vc8/compilers.py
    code        the address ranges of the game's own code. What lies outside is not counted
    thunks      the exe's incremental-link jmp thunks: the first address, and the one behind the last. Both 0: it has none
    data        where the data starts: past the end of .text
    built_at    the folder the original was built in, as its __FILE__ strings start
    crt         /MT or /MD: how the original was linked with the C runtime
    subsystem   windows, or console for a program that starts at main
    helpers     functions of the C runtime that the compiler calls on its own
    imports     .def files for DLLs that the toolchain has no import library for

Correct it by hand where it is wrong, then run `make refresh`. After another `compiler`, run `make vc8` first.
As a command, this prints the folder of the compiler below the toolchain's.
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FILE = ROOT / "config/game.json"

if not FILE.is_file():
    sys.exit("this repository has no game yet: run make init EXE=/path/to/Game.exe NAME=SHORTNAME (README.md)")
GAME = json.loads(FILE.read_text())


def address(text):
    return int(text, 16)


NAME, TITLE, EXE, REPOSITORY = (GAME[key] for key in ("name", "title", "exe", "repository"))
CODE = tuple((address(first), address(end)) for first, end in GAME["code"])
THUNKS = tuple(map(address, GAME["thunks"]))
DATA = address(GAME["data"])
BUILT_AT, CRT, SUBSYSTEM = GAME["built_at"], GAME["crt"], GAME["subsystem"]
COMPILER = GAME["compiler"]
HELPERS = {address(at): name for at, name in GAME["helpers"].items()}
IMPORTS = tuple(GAME["imports"])

if __name__ == "__main__":
    sys.path.insert(0, str(ROOT / "tools/decomp-tools"))
    from vc8 import compilers
    print(compilers.get(COMPILER).folder)
