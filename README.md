# decomp-template-vc8

<!-- progress -->
<img src="docs/badges/exact.svg" alt="exact match: 83.936%" width="194" height="28"> <img src="docs/badges/functions.svg" alt="functions matched: 4 / 5" width="217" height="28"> [![build](https://img.shields.io/github/actions/workflow/status/opensagadev/decomp-template-vc8/build.yml?branch=main&style=for-the-badge&label=build)](https://github.com/opensagadev/decomp-template-vc8/actions/workflows/build.yml)

<details>
<summary>What the numbers mean, and more detail</summary>

- **Exact match**: 209 of 249 bytes of game code sit in functions that compile to the
  original's exact bytes. One differing instruction and the whole function does not count.
- **Functions matched**: by count, 4 of 5 game functions. Statically linked libraries are
  not counted.
- 0 more are written but not exact, 0 are not written but have a name, and
  1 have no name yet.
- What each number counts exactly: [docs/manifest.md](docs/manifest.md#what-is-counted).

</details>
<!-- /progress -->

**decomp-template-vc8** is a starting point for matching decompilations of Windows games built with Visual C++ 2005 or 2003: C and C++
source that compiles with the original compiler into the exact bytes of the original executable. It has the compiler setup, the
matching tools, the CI checks and the documentation of [saga-pc](https://github.com/opensagadev/saga-pc) and
[lij1](https://github.com/opensagadev/lij1), ready for another game.

Until you add your game, it is the decompilation of a small program, `hello.exe`, with one function left to match. The numbers
above are for that one.

## Quick start

You need Linux (or WSL) and your own copy of the game: a 32-bit executable without packing or copy protection.

Press **Use this template** at the top of this page and create your repository. Then:

```sh
git clone --recurse-submodules https://github.com/YOU/YOUR-REPOSITORY
cd YOUR-REPOSITORY
make setup                       # once per clone: compiler, SDK, wibo, Python packages, git hooks
. .venv/bin/activate             # in every new shell
make match                       # the sample: should end with 0 differ
make init EXE=/path/to/Game.exe NAME=GAME TITLE="The full name"
git add -A && git commit -m "Set up GAME"
```

`make init` reads which compiler built the game, and downloads it if it is another one than the sample's. It finds the game's functions, names those of the C runtime and the DirectX SDK, writes the hashes that let CI check
matches without the game, and replaces the sample and this README with your game's. The executable goes into `res/orig/`, which
Git ignores.

Then, for one function:

```sh
make next                        # the functions most ready to match, and why
make brief FUNC=0x...            # everything known about one
make new FUNC=0x... NAME=...     # start it in its file
tools/decomp.py symbols --set 0x... NAME   # once it is written: this is its address
make match FUNC=0x...            # until it says matched
make proof                       # format, match, check, README numbers: one verdict
```

To try that before you have a game, match the sample's [last function](docs/sample.md). The details are in
[setup](docs/setup.md) and [the workflow](docs/workflow.md), and all other pages in [docs/README.md](docs/README.md).

## Contributing

Improvements to the setup, the checks and the documentation are welcome here. The matching tools are in
[decomp-tools](https://github.com/opensagadev/decomp-tools), which every game uses as a submodule: change them there, and
Dependabot offers the new version to each game.

## Credits

This template stands on [lij1](https://github.com/opensagadev/lij1) and [saga-pc](https://github.com/opensagadev/saga-pc) by
[opensaga](https://opensaga.dev/), and on [lb1](https://github.com/wasdhjklxyz/lb1), where many of the tools started.
[docs/credits.md](docs/credits.md) has the full list.

## License

Source is distributed under [GNU GPL version 3](LICENSE), and so is a decompilation that starts from it. No game or part of one
is included; `hello.exe` was written for this template.
