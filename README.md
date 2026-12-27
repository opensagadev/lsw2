# LEGO Star Wars II: The Original Trilogy

<!-- progress -->
<img src="docs/badges/fuzzy.svg" alt="fuzzy match: 29.797%" width="194" height="28"> <img src="docs/badges/exact.svg" alt="exact match: 24.765%" width="194" height="28"> <img src="docs/badges/functions.svg" alt="functions matched: 2,510 / 6,202" width="277" height="28"> [![build](https://img.shields.io/github/actions/workflow/status/opensagadev/starwars2/build.yml?branch=main&style=for-the-badge&label=build)](https://github.com/opensagadev/starwars2/actions/workflows/build.yml)

<details>
<summary>What the numbers mean, and more detail</summary>

- **Fuzzy match**: the share of all game code, by size, that lines up with the original. A function that
  is written but not exact counts for the part that matches, an unwritten one for nothing.
- **Exact match**: 429,358 of 1,733,750 bytes of game code sit in functions that compile to the
  original's exact bytes. One differing instruction and the whole function does not count.
- **Functions matched**: by count, 2,510 of 6,202 game functions. Statically linked libraries are
  not counted.
- 145 more are written but not exact, 101 are not written but have a name, and
  3,446 have no name yet.
- What each number counts exactly: [docs/manifest.md](docs/manifest.md#what-is-counted).

</details>
<!-- /progress -->

A matching decompilation of *LEGO Star Wars II: The Original Trilogy*: C and C++ source that compiles with the original compiler (Visual C++ 2003) into
the exact bytes of the original `LegoStarWarsII.exe`.

`src/` compiles function by function and is compared with the original. `make link` also makes a program of it, with a
stand-in for each function and variable that is still missing.

## Quick start

You need Linux (or WSL) and your own copy of the game.

```sh
git clone --recurse-submodules https://github.com/opensagadev/starwars2
cd starwars2
make setup                           # once per clone: compiler, SDK, wibo, Python packages, git hooks
. .venv/bin/activate                 # in every new shell
mkdir -p res/orig
cp /path/to/LegoStarWarsII.exe res/orig/          # your copy (res/README.md)
make verify                          # checks it is the right build
make match                           # compare everything: should end with 0 differ
```

Then, for one function:

```sh
make next                            # the functions most ready to match, and why
make brief FUNC=0x...                # everything known about one
make new FUNC=0x... NAME=...         # start it in its file
tools/decomp.py symbols --set 0x... NAME   # once it is written: this is its address
make match FUNC=0x...                # until it says matched
make proof                           # format, match, check, README numbers: one verdict
```

The details are in [setup](docs/setup.md) and [the workflow](docs/workflow.md).

## Contributing

Read the [rules for a contribution](docs/workflow.md#rules-for-a-contribution) and the
[source rules](docs/source-rules.md) before your first change. They also apply to AI agents.
All other pages are listed in [docs/README.md](docs/README.md).

A function that is close but not exact is welcome too: `make proof` records it as such in
`matching.json`, and someone can finish it.

## License

Source is distributed under [GNU GPL version 3](LICENSE). This independent project does not distribute the original
game or its assets, which remain the property of their respective owners, and is not affiliated with or endorsed by them.
[docs/credits.md](docs/credits.md) lists what it builds on.
