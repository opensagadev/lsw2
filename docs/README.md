# Documentation

Read the [rules for a contribution](https://github.com/opensagadev/decomp-tools/blob/main/docs/workflow.md#rules-for-a-contribution) first, and the
[source rules](https://github.com/opensagadev/decomp-tools/blob/main/docs/source-rules.md) before you edit `src/`.

The pages that hold for every game are in [decomp-tools](https://github.com/opensagadev/decomp-tools/blob/main/docs/README.md), and in your clone in `tools/decomp-tools/docs/`:

- [setup](https://github.com/opensagadev/decomp-tools/blob/main/docs/setup.md)
- [workflow](https://github.com/opensagadev/decomp-tools/blob/main/docs/workflow.md)
- [source rules](https://github.com/opensagadev/decomp-tools/blob/main/docs/source-rules.md)
- [matching a function](https://github.com/opensagadev/decomp-tools/blob/main/docs/matching.md)
- [CI checks](https://github.com/opensagadev/decomp-tools/blob/main/docs/ci-checks.md)
- [tools](https://github.com/opensagadev/decomp-tools/blob/main/docs/tools.md)
- [how a match is checked, and the numbers](https://github.com/opensagadev/decomp-tools/blob/main/docs/manifest.md)
- [compiler notes](https://github.com/opensagadev/decomp-tools/blob/main/notes/README.md): why code matches or not

This folder has what is true for this repository only:

- [game.md](game.md): the filler that is allowed, and the disc protection's markers.
- [mapping/linkmap.md](mapping/linkmap.md): source files the executable names, by address (generated).
- [credits.md](credits.md): the projects and sources that this one leans on.
- `functions/<addr>.md`: a note on one function that is stuck or was hard: what was tried, and what blocks it. `make brief`
  prints it.
