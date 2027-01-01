# Setup

How to get a working environment on Linux or WSL. Everything fetched lands inside the repository in
ignored directories (`build/`, `src/lib/`, `ghidra/`).

## The original executable

You supply it: copy your own to `res/orig/`. [res/README.md](../res/README.md) has its name, size and hash. Other releases
have a different file and do not pass `make verify`.

`make verify` compares it with `config/checksum.sha1`, the only definition of "the binary". No tool
writes to `res/`.

## Tools

```sh
sudo apt-get install git make binutils llvm python3-venv   # the names on Debian and Ubuntu
make setup                                                 # everything else, once per clone
. .venv/bin/activate                                       # in every new shell
```

`make setup` turns on the git hooks (`make hooks`), gets the compiler and wibo (`make vc8`), and installs the pinned
Python packages of `tools/decomp-tools/requirements.txt`, clang-format and clang-tidy among them, into `.venv/`. In an active
virtual environment it uses that one. Keep the environment active when you commit: the hooks run Python.

Only for some tools:

| tool | version | why |
|---|---|---|
| gdb | any | `tools/decomp-tools/decomp.py c2trace` only |
| lld | 17 or later | `make ghidra-import` only |
| Ghidra and a JDK | 12.x, 25 | optional: the easiest way to read the original |

## The compiler

`COMPILER` in `tools/settings.py` names what built the original:

| `COMPILER` | `cl.exe` | folder |
|---|---|---|
| `vc8-sp1` | Visual C++ 2005 SP1, 14.00.50727.762 | `msvc8` |
| `vc71-sp1` | Visual C++ 2003 SP1, 13.10.6030 | `msvc71-sp1` |
| `vc71` | Visual C++ 2003, 13.10.3077 | `msvc71` |

`make init` reads it from the executable. One built with Visual C++ 2003 can leave out whether it had the service pack:
`make init` then takes `vc71` and says so. The two make different code for some functions with a `/GS` cookie. If those don't
match, set the other one, and run `make vc8` and `make refresh`.

`make vc8` downloads into `build/tools/`: that compiler with its own headers and libraries
(`msvc8/` or its folder above), the August 2007 DirectX SDK (`dxsdk/`), and
[wibo](https://github.com/decompals/wibo) (`bin/`), which runs the compiler on Linux.
The script is `vc8/setup.py` in `tools/decomp-tools`. It checks
every file against `vc8/toolchain.json` there. Compilers are not redistributable, so the repository has
hashes, never the files.

To keep them elsewhere, run `make vc8 TOOLCHAIN=FOLDER`, set `VC8`, `WINSDK6` and `DXSDK` to the compiler's folder,
its `PlatformSDK` and `dxsdk` in it, and put its `bin` on `PATH`.

### Flags

`CFLAGS` in `tools/settings.py` is the one place: `/O2 /Oy /GS /EHsc /MT /Gd /Gy /Z7`, or `/MD` where `make init` found that the
game uses `msvcr80.dll` or `msvcr71.dll`. C files have no `/EHsc`. Files with other flags go into `EXCEPTIONS` there. Do not use `/Zi`: it
needs a helper process wibo cannot run.

They fit most games of the time, but nothing in the executable names them, so check them with the first functions:

| what the original's code shows | flag |
|---|---|
| `push ebp; mov ebp, esp` in every function, also the smallest | `/Oy-` |
| every function stores its variables back to the stack at once | `/Od` |
| the shortest form of everything (`xor eax, eax; inc eax` for `return 1`), and functions at odd addresses | `/O1` |
| no call to `__security_check_cookie` in functions with a local `char` array | `/GS-` |
| functions that return a computed `float` don't first store it and load it again | `/fp:fast` (Visual C++ 2005) |
| a computed `float` is stored and loaded again before each use | `/Op` (Visual C++ 2003, which has no `/fp`) |
| an exception frame (`fs:[0]`) in functions that have a destructor to run, but call nothing that could throw | `/EHa` |

## Shared tools

`tools/decomp-tools` is a submodule with the tools and compiler notes that several of these decompilations use. It is
pinned to a tag of [decomp-tools](https://github.com/opensagadev/decomp-tools); change a shared tool there, then move
the pin here.

## Reference source

Only for a game on the engine of the LEGO games (Traveller's Tales): `make reference` fetches the newest
[saga-pc](https://github.com/opensagadev/saga-pc) and [saga](https://github.com/opensagadev/saga), both GPL-3.0, into
`build/reference/`. Run it again to update them. `make new` then inserts their body of a function, and `make refresh` finds the
functions that are the same. Copy, never include: this game has its own layouts.

## Third-party code

If the game has open source libraries built into it, do not commit them: name their releases in `LIBRARIES` in
`tools/settings.py`. The tools then fetch them from the official repositories into the ignored `src/lib/` before they compile
anything. `vc8/toolchain.json` in `tools/decomp-tools` has the releases to choose from, with the hash of every file; add one that
is missing there. Their code counts as the game's until `CODE` in `tools/settings.py` leaves it out.

## Editor

`make editor`, a part of `make setup`, writes `build/compile_commands.json`: clangd then parses `src/` the way the compiler
sees it. Run it again when files were added. clang is stricter than that: `.clang-tidy` lists the warnings that code here still gives.

## Ghidra

Optional: `make new` and `make match` do not need it. By hand, `export GHIDRA_INSTALL_DIR=/path/to/ghidra`
and put the JDK's `javac` on `PATH`.

- `make ghidra-import` builds the project from scratch in `ghidra/` (30 to 60 minutes), seeded with what
  the repository knows: function starts, names, prototypes and types from `src/`, and Function ID for the static CRT. Then
  `make refresh` replaces the function list that `make init` wrote with Ghidra's.
- `make ghidra-sync` brings an existing project up to date after a pull, and writes Ghidra's pseudo-C of
  every unmatched function to `build/ghidra-c/`, which `make brief` points to.
- `make ghidra` opens it with a plugin that colors the listing: green is matched, amber written but not exact, red not
  matched, blue library or compiler code, purple linker code. Its panel shows the source of what you
  click and steps to the next unmatched item. Change the colors under Edit > Theme (`color.*`).

Never open the GUI while one of the other targets runs: headless Ghidra holds the project lock.

## Repository layout

| path | contents |
|---|---|
| `src/` | the decompiled source ([which file](source-rules.md#which-file)) |
| `config/` | the hashes, names and other data ([manifest.md](manifest.md#files)) |
| `tools/` | [the tools](tools.md) |
| `docs/` | [the documentation](README.md) |
| `res/orig/` | your copy of the executable (ignored) |
| `build/`, `src/lib/`, `ghidra/` | fetched or generated, ignored. After `rm -r build`, run `make setup` again |
