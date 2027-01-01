#!/usr/bin/env python3
"""The shared decomp tools for this repository: tools/decomp.py TOOL ARGUMENTS...

    tools/decomp.py whyline 0x0041de50       # address or name of a function in src/
    tools/decomp.py TOOL --help

The tools are in the submodule tools/decomp-tools. ThisGame is all they have to know about this repository. The scripts
beside this one get them with `import decomp` first, then `from vc8 import ...` or `from annotated import ...`.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import match  # noqa: E402  (puts the shared tools on the path)
import progress  # noqa: E402
import settings  # noqa: E402
import annotated  # noqa: E402
from annotated import game  # noqa: E402
from vc8 import project  # noqa: E402


class ThisGame(game.Game):
    helpers = settings.HELPERS
    notes = progress.NOTES
    # ghidra's dump also names library code; without one, the committed list
    listings = (match.ROOT / f"ghidra/{settings.EXE}.stats.tsv", progress.FUNCS)
    function_tool = "tools/func.py"
    vendored = ("src/lib",)
    link_libraries = ("d3dx9", "d3d9", "dxguid", "DxErr9", "dsound", "dinput8", "XInput")
    link_imports = settings.IMPORTS
    link_subsystem = settings.SUBSYSTEM

    def known(self):
        sizes, names = super().known()
        return sizes, names | progress.read_names()


GAME = ThisGame()
project.setup(GAME)

if __name__ == "__main__":
    sys.exit(annotated.run(GAME))
