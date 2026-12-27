# Documentation

Read the [rules for a contribution](workflow.md#rules-for-a-contribution) first, and
[source-rules.md](source-rules.md), which owns the rules for how source is written, before you edit `src/`.

## Getting started

- [setup.md](setup.md): system packages, the executable you supply, the pinned toolchain and its flags,
  the Ghidra project, and the repository layout.
- [workflow.md](workflow.md): the steps for one function, proving a change with `make proof`, and the rules for a
  contribution.
- [matching.md](matching.md): how to make a function match: the loop, what to fix first, and what to try when it is
  almost there.
- [ci-checks.md](ci-checks.md): what CI enforces, the message each check prints and what to do about it.
- [tools.md](tools.md): the tools, what each does and when to use it.
- [manifest.md](manifest.md): how matches are checked without the game, what the README numbers count,
  and which files are generated from what.

## Compiler: why code matches or not

The [compiler notes](https://github.com/opensagadev/decomp-tools/blob/main/notes/README.md) are shared
with the other games, here under `tools/decomp-tools/notes/`: look up what your diff shows, and open that one
page. The addresses in them are other games': what the compiler does carries over, a layout or a name does
not.

## Mapping: what is where in the executable

- [mapping/linkmap.md](mapping/linkmap.md): source files the executable names, by address (generated).

## Functions

`functions/<addr>.md` is a note on one function that is stuck or was hard: what was tried, and what
blocks it. `make brief` prints it.

[credits.md](credits.md) lists the projects and sources that this one leans on.
