#!/usr/bin/env python3
"""Check matches without the exe (CI, or anyone without one).

    tools/manifest.py verify [-s] [file...] compile src/ and compare every function and
                                            variable with config/retail-hashes.csv
                                            (needs VC8, not the exe); -s also reports
                                            the inexact ones. Exit code = number of
                                            problems.
    tools/manifest.py generate              the same as tools/decomp.py retail: write
                                            that file (needs the exe and VC8)
    tools/manifest.py allow                 rewrite config/unchecked.tsv: a
                                            maintainer's word for what src/ compiles
                                            unchecked

A function passes when it has the hash of the original's bytes with every
address filled in from config/symbols.csv (tools/decomp-tools/annotated/retail.py).
docs/manifest.md says what that proves and what the file publishes.

A full verify also checks that no address has two functions
(duplicate_addresses), that no two files' matched address ranges interleave
(verify_layout), and that src/ compiles nothing that escapes all of this
(tools/decomp-tools/annotated/surface.py).

MANIFEST is written from the exe for the tools that search for a match. It
says where each operand of the original points.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.modules.setdefault("manifest", sys.modules[__name__])  # one copy for both, also as a command
import match  # noqa: E402

ROOT = match.ROOT
HASHES = ROOT / "config/retail-hashes.csv"
MANIFEST = ROOT / "build/manifest.tsv"
STARTS = ROOT / "config/starts.txt"
UNCHECKED = ROOT / "config/unchecked.tsv"
NOTES = ONLY_NOTES = ROOT / "docs/functions"
PRAGMAS = set()
# Third-party code the game really was built from, asm and all, and its license: {path: sha256 of the file}. Pinned by
# content: an edit to one of these files is checked like any other file.
ALLOWED = {}
# The game's own functions that were asm in its source. Each entry pins one
# function, from its first line to the closing brace, so asm can neither
# grow nor sit in an inexact function, and adding one needs the maintainer. What an entry needs: docs/manifest.md, "Asm".
# {address: the digest of its pinned text}
ASM = {
    # PCVecMtxTransformClipBlocks: saves every register it uses itself, inside the frame the compiler made.
    0x00555980: "d927f27737b08c0d25d3bfcaed0b1d8fd84990d1688e8fd0e1d2f5dc19c0c044",
    # CpuDetectFeatures: pushfd, popfd and cpuid, which the compiler never generates from C; the source is saga-pc's.
    0x005aa9d0: "ed234d7b0d2493507f2545df18d7b1c020cecd58cd706d822afa3412b32bee71",
    # The disc protection's markers of src/legoapi/protect.h, at the start and the end of each; the rest is C++.
    0x004b7eb0: "3bcb0432f32dbe9feceb0fb6ab33a020b6e9a47e6e13d986795c7fb9b1756975",  # FUN_004b7eb0
    0x004b7f10: "8ca0b40791d0b3d45d4c519db42b01ca5d39e5b7081628746ebc7f17c77be79e",  # InitOnce
    0x004c21c0: "6bfa33d88fab88bd3b67fa6e3a6957a0ce11e4a80c86c3d725a6ae6f70c6415a",  # ResetCharacterBuffer
    0x004c2240: "07c464ea6e9a5a7195b9b96b9578b9bb518bac5c58cf13e3a42a58e0425c844b",  # PauseGame
    0x004c2400: "d923abbe6c8fee8f08b2ab8a77a638e20aefd8e521cd3f07b8465e28dc7ecdac",  # ResumeGame
    0x004c2480: "ed0899003b6006a005a8cd85e2c81b549708b219477e8d4b99f535e2e8b337ef",  # IsSRHacked1
    0x004c24b0: "fc6e0b15846ac2ec17670c116841bcd39d6cd83a84e02db08c5248e5af2db1b3",  # ProcessGameIfPaused
    0x004c2560: "9608b0b981e138df115fc628b33dab8279f94f2b63238c1c9e5f6601fd5b35ac",  # NoRender
    0x004c2620: "9d93006da261d96dfeccd7bb60f1997dd0a5c819d1469b152fcdcccadc019e08",  # UpdateStarField
    0x004c2670: "37dfcf7fca0b039a502e80d9add48a8170fe8b4ccfaad6727a29c968f01b480b",  # InitLevVehicle
    0x004c27a0: "878168fe998cd0293a93222830215bf99e4aae01cd8a3c61805215160c104ea5",  # CompleteLevel
    0x004c2820: "9f0ceb7256081943fb1ef2de344e118c940c378bbf9dc9869fe4b227448ae2ed",  # IsSRHacked3
    0x004c2850: "e6f878cfeaebcc4b79318f1a85a61d427e71a9f039a1cd81b79ca6b1292740e4",  # KillBossCompleteLevel
    0x004c28a0: "303cdbc5af110d45075044338d6716e9d2b7b7058a4987a04a2ac8eabe77867c",  # KillBossNewLevel
    0x004c28f0: "da2a617abcd3445b559a5d79ae98c95a779b80afc0c6cf5fc2c201d4ba0f7bbf",  # KillBossPlayCutScene
    0x004c2950: "92ec1ae81b4d0050e7885f3f7126f682033c814815f212422aef5998997f7f2e",  # IsSRHacked4
}

# Headers whose macros are asm of the game's own source: {file: sha256}. Only the functions in ASM may use them.
ASM_MACROS = {
    "src/legoapi/protect.h": "e0578ec418c5217ea5e18abb73658d51d242b33c1e6ccbf1f1fb7517fe356e35",
}

# Files whose matched functions are not one contiguous run of the exe, though
# the linker lays a translation unit out contiguously: {file: why}. Inlines and
# templates the linker folded away can land elsewhere, and are listed here with
# what they are. Any other entry is debt: split the file, delete the entry (one
# that no longer interleaves with a file outside this table is an error, so the
# table only shrinks).
LAYOUT_EXEMPT = {
    "src/legogame/shop.cpp": "its copies of the inline VuMtxRotateX, VuMtxRotateY and VuMtxRotateZ of vumtx.h are folded into those of "
                             "customise.cpp, torpedo.cpp and move.cpp; the bytes match and its other functions lie at 0x4c5bf0-0x4cb610",
    "src/legogame/gizmopickup.cpp": "its copies of the static VuMtxRotateX and VuMtxRotateY are folded into those of the "
    "files at 0x00426ee0 and 0x004d88d0: the same 182 bytes, called with the matrix in eax",
    "src/legogame/grabber.cpp": "its copy of the static VuMtxRotateX of vumtx.h is folded into the one of customise.cpp",
}

from annotated.verifying import *  # noqa: E402,F403

if __name__ == "__main__":
    run()  # noqa: F405
