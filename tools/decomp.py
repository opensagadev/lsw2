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

    def analysis_flags(self):
        """How clang reads src/ the way the original's compiler sees it. It is stricter, so some warnings about code that matches are off."""
        kits = (match.VC8 / "include", match.DXSDK / "Include", match.WINSDK6 / "Include")
        return ["--driver-mode=cl", "--target=i686-pc-windows-msvc", "-fms-compatibility-version=14.00", "-fms-extensions",
                "/X", "-nobuiltininc", *(flag for folder in kits for flag in ("-imsvc", str(folder))), f"/I{match.SRC}",
                "/D_WIN32", "/D_M_IX86=600", "/DWIN32", "/D_Complex=_Complex_",
                # clang has these as builtins with other types
                "/D_interlockedbittestandset=_interlockedbittestandset_",
                "/D_interlockedbittestandreset=_interlockedbittestandreset_",
                "-Wno-microsoft", "-Wno-unused-value", "-Wno-writable-strings", *self.built_with.analysis_flags]

    def known(self):
        sizes, names = super().known()
        return sizes, names | progress.read_names()


GAME = ThisGame()
project.setup(GAME)

if __name__ == "__main__":
    sys.exit(annotated.run(GAME))
