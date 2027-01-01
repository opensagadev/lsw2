# What is particular about LSW2

These add to [the source rules](https://github.com/opensagadev/decomp-tools/blob/main/docs/source-rules.md).

## Filler

Some functions have filler that the maintainer allowed: a `volatile` read, an empty call or a test without effect, each marked
`// Filler: ...`. New filler needs the maintainer.

## The disc protection's markers

`src/legoapi/protect.h` has the markers of the disc protection, which are inline assembly. It is the one header in
[`ASM_MACROS`](https://github.com/opensagadev/decomp-tools/blob/main/docs/manifest.md#asm) of `tools/settings.py`.
