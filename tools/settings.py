"""What the tools have to know about this game. `make init` of the template finds it in the exe, except for the sources
among LIBRARIES. After a correction, run `make refresh`; after another COMPILER or library, `make vc8` first.
"""

# the short name of the project; also what `// TODO NAME 0x...` comments start with
NAME = "LSW2"

# the game's full name
TITLE = "LEGO Star Wars II: The Original Trilogy"

# the file name of the original in res/orig/
EXE = "LegoStarWarsII.exe"

# owner/name on GitHub, or empty
REPOSITORY = "opensagadev/lsw2"

# what built the original: a name in tools/decomp-tools/vc8/compilers.py
COMPILER = "vc71"

# what it was built with: names in tools/decomp-tools/vc8/toolchain.json. The ones we compile go into src/lib/
LIBRARIES = ["dxsdk-aug2007"]

# the address ranges of the game's own code. What lies outside is not counted
CODE = [(0x00401000, 0x005cc283), (0x005dc0c1, 0x005dc83f)]

# addresses of library functions in CODE that have no name in config/functions.tsv
LIBRARY_FUNCTIONS = ()

# the exe's incremental-link jmp thunks: the first address, and the one behind the last. Both 0: it has none
THUNKS = (0x00000000, 0x00000000)

# where the data starts: past the end of .text
DATA = 0x005dd000

# the folder the original was built in, as its __FILE__ strings start
BUILT_AT = ""

# /MT or /MD: how the original was linked with the C runtime
CRT = "/MT"

# its compiler flags. /Gy only changes packaging: one COMDAT section per function, so each function's size is exact.
# tools/decomp-tools/docs/setup.md#flags says how to tell which flags the original had. C files get no /EHsc
CFLAGS = ["/nologo", "/c", "/O2", "/Oy", "/GS", "/EHsc", CRT, "/Gd", "/Gy", "/Z7"]

# files and folders of src/ that need other flags, proven by matching: {"lib/libvorbis/lib": {"/GS": "/GS-"}} replaces
# one, "" drops it, and {"/O2": "/O2 /Op"} adds one
EXCEPTIONS = {
    "gameapi": {"/O2": "/O2 /Op"},
    # Bionicle Heroes' code for this layer matches only without optimization and with frame pointers. Without /GF: the
    # exe holds each of its string literals as often as the code writes it.
    "nu2api/nuwin32": {"/O2": "/Od /Ob0", "/Oy": ""},
    # no /GF here either: /Ox is /O2 without it and /Gy
    "nu2api/gamelib/pc/saveload.c": {"/O2": "/Ox"},
    # nor here: one more time ".\\pc\\nutex.c" for each allocation of nutex.c, in .data (nucore's literals are pooled)
    "nu2api/nu3d": {"/O2": "/Ox"},
    "nu2api/numath/nugamma.c": {"/O2": "/Ox"},
    # its literals are pooled
    "nu2api/nu3d/pc/shadergen.cpp": {"/Ox": "/O2 /Ob1"},
    "nu2api/gamelib/pc/debris_pc.cpp": {"/O2": "/O2 /Op"},
    # BinkPlayerRender, BinkPlayerBlit and three more call small functions that /Ob2 would inline
    "nu2api/nufmv/pc/Bink": {"/O2": "/O2 /Ob1"},
}

# whether it was linked with /opt:ref and /opt:icf: without what nothing uses, equal functions once
FOLDS = False

# windows, or console for a program that starts at main
SUBSYSTEM = "windows"

# functions of the C runtime that the compiler calls on its own
HELPERS = {
    0x005cc340: "__ftol2",
    0x005cc330: "@__security_check_cookie@4",
    0x005ce3e0: "_memset",
    0x005cc2e0: "__allshl",
    0x005cc6d0: "__allmul",
    0x005cd980: "__alldiv",
    0x005cd330: "__aulldiv",
    0x005d7d10: "__aulldvrm",
}

# .def files for DLLs that the toolchain has no import library for
IMPORTS = ["tools/imports/binkw32.def"]

# `make Debug`: the same code with a console, a PDB where Wine is installed, and the event that the disc protection's loader made
BUILDS = {"Debug": {
    "exe": "LegoStarWarsII_debug.exe",
    "sources": ["debug/loader_event.cpp"],
    "flags": ["/subsystem:console", "/entry:WinMainCRTStartup", "/DEBUG"],
}}

# folders of src/ that only such a build has
NOT_BUILT = ("debug",)

# the folder in src/ for a function that nothing places
GAME_FOLDER = "game"

# the game's own functions that were asm in its source: {address: the digest of its text}. Each entry pins one function, from
# its first line to the closing brace, so asm can neither grow nor sit in an inexact function. Adding one needs the
# maintainer; what it needs: tools/decomp-tools/docs/manifest.md, "Asm"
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

# headers whose macros are asm of the game's own source: {file: sha256}. Only the functions in ASM may use them
ASM_MACROS = {
    "src/legoapi/protect.h": "e0578ec418c5217ea5e18abb73658d51d242b33c1e6ccbf1f1fb7517fe356e35",
}

# third-party code the game really was built from, asm and all, and its license: {path: sha256 of the file}. An edit to one
# of these files is checked like any other file
ALLOWED = {}

# files whose matched functions are not one contiguous run of the exe, though the linker lays a translation unit out
# contiguously: {file: why}. Inlines and templates the linker folded away can land elsewhere, and are listed here with what
# they are. Any other entry is debt: split the file, delete the entry (one that no longer interleaves with a file outside
# this table is an error, so the table only shrinks)
LAYOUT_EXEMPT = {
    "src/legogame/shop.cpp": "its copies of the inline VuMtxRotateX, VuMtxRotateY and VuMtxRotateZ of vumtx.h are folded into those of "
                             "customise.cpp, torpedo.cpp and move.cpp; the bytes match and its other functions lie at 0x4c5bf0-0x4cb610",
    "src/legogame/gizmopickup.cpp": "its copies of the static VuMtxRotateX and VuMtxRotateY are folded into those of the "
    "files at 0x00426ee0 and 0x004d88d0: the same 182 bytes, called with the matrix in eax",
    "src/legogame/grabber.cpp": "its copy of the static VuMtxRotateX of vumtx.h is folded into the one of customise.cpp",
}
