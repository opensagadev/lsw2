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
