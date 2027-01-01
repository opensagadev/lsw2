# What is particular about LSW2

## Filler

Some functions have filler that the maintainer allowed: a `volatile` read, an empty call or a test without effect, each marked
`// Filler: ...`.

## The disc protection's markers

`src/legoapi/protect.h` has the markers of the disc protection, which are inline assembly. It is the one header in
[`ASM_MACROS`](https://github.com/opensagadev/decomp-tools/blob/main/docs/manifest.md#asm) of `tools/settings.py`.

## The Debug build

`make Debug` links `build/LegoStarWarsII_debug.exe`: the same code and flags, with a console, and a PDB where Wine is installed.
The game's source has no `#ifdef` for it. `src/debug/` is what it has more: it makes the event that `IsSRHacked1`, `IsSRHacked3` and
`IsSRHacked4` ask for. The loader of the disc protection made it, and without it a few places of the game don't work.
