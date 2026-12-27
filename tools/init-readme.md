# @TITLE@

<!-- progress -->
<!-- /progress -->

A matching decompilation of *@TITLE@*: C and C++ source that compiles with the original compiler (@COMPILER@) into
the exact bytes of the original `@EXE@`.

`src/` compiles function by function and is compared with the original. `make link` also makes a program of it, with a
stand-in for each function and variable that is still missing.

## Quick start

You need Linux (or WSL) and your own copy of the game.

```sh
git clone --recurse-submodules https://github.com/@REPOSITORY@
cd @FOLDER@
make setup                           # once per clone: compiler, SDK, wibo, Python packages, git hooks
. .venv/bin/activate                 # in every new shell
mkdir -p res/orig
cp /path/to/@EXE@ res/orig/          # your copy (res/README.md)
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
