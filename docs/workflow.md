# Workflow

The rules for the source you write are in [source-rules.md](source-rules.md).

## The first functions

After `make init` nothing has a name yet, except the functions of the libraries. A good start:

- `docs/mapping/linkmap.md` lists the source files that the executable names, and the functions that belong to them.
- `tools/decomp-tools/decomp.py units` shows more places where an original file starts.
- `make next` lists small functions that call nothing unknown. `sort -k2n config/functions.tsv` has all of them.
- Is there another release with symbols, a demo with a `.pdb` or `.map`, or source of a related game? That is worth more than
  anything the tools can do. Put checked names into `config/confirmed.txt`: `make next` and `make todo` prefer functions with a name.
- Write a few functions of different kinds and compare. If every one differs in the same way, the
  [flags](setup.md#flags) are wrong: settle those first.

## One function

1. **Pick.** `make next` lists the functions most ready to match, and why. `make todo` writes the list of all
   with a name to `build/todo.md`.
2. **Look.** `make brief FUNC=0x...` prints what is known: name and where it is from, file, callers and
   callees, globals, and the note in `docs/functions/`.
   `tools/decomp-tools/decomp.py func row 0x...` adds the types in the file and the disassembly.
3. **Write.** `make new FUNC=0x... NAME=...` picks the file and leaves a TODO there. Write the function in its place, then
   give it its address: `tools/decomp-tools/decomp.py symbols --set 0x... NAME`. Without `FUNC` it picks a small one at
   random. Runs of one-line getters and setters between matched functions are written by `tools/decomp-tools/decomp.py tiny`.
4. **Compare.** `make match FUNC=0x...` prints original and recompiled side by side, `!` on the lines
   that differ; `make diff FUNC=0x...` does so for a match too. `tools/decomp-tools/decomp.py func why 0x...` gives the score, what
   to fix first, and the source lines behind each difference. The order of fixes is in
   [matching.md](matching.md#what-to-fix-first); the technique is in
   [the compiler notes](https://github.com/opensagadev/decomp-tools/blob/main/notes/README.md).
5. **Settle.** If it is not exact, leave it in `src/` and write a short `docs/functions/<addr>.md` with
   what you tried and what blocks it.
6. **Prove.** Run `make proof` and commit what it wrote with your change. It records in `matching.json` whether the
   function is exact.

The executable decides identity, constants, layouts and control flow. The source of a related game is only a starting point.

## Proving a change

`make proof` formats `src/`, brings `config/symbols.csv` up to date, checks every function against the original's hashes as CI
does, and writes the result into `matching.json`. Then it compares the exact functions with the executable
(`tools/decomp-tools/decomp.py match`) and writes the numbers into the README and `docs/badges/`. It fails when a function that was exact no
longer is. If that is meant, `tools/decomp-tools/decomp.py results 0x...` records it. The log of the comparison is `build/match.log`.

The parts, when you need one:

| run | what it checks | needs |
|---|---|---|
| `make check` | every function that `matching.json` calls exact, and every new one, against [the hash of the original's](manifest.md). CI runs this one, and its answer is the final one | VC8 |
| `make check-source` | the forms [source-rules.md](source-rules.md) bans, and clang-tidy. CI runs it too | VC8, clang-tidy |
| `make link` | the source files fit together into one program, `build/` ([what it is](#the-linked-program)). CI runs it too | VC8 |
| `make match` | the same against the real bytes, with a diff, and what each relocation points at | VC8, exe |
| `tools/decomp-tools/decomp.py reloccheck` | also the initial value of every variable those relocations point at | VC8, exe |
| the pre-commit hook | format, `make match` and `make check` on the staged files; everything when a header is staged | VC8, exe |

There is no third state between exact and not exact. A function that behaves correctly but has other bytes is not exact.

## The linked program

`make link` (or only `make`) compiles `src/` and links it with the libraries the game uses into an `.exe` in `build/`,
with a `.map` beside it. A function that is not written yet stops the program and sends its name to a debugger
(`OutputDebugString`). A variable that nobody defines is there, with zeros instead of its first value. The last line
counts both, so it says what a complete program still lacks. Nothing in it comes from the original executable, and
nothing is at the original's address.

To start, it needs the DLLs beside it that the original needs.

## When something bigger changes

| what changed | what to do | what catches a miss |
|---|---|---|
| a shared header or struct layout | a full `make match` | `DIFF` for each function that no longer matches |
| a function moves to another file | move it, then `tools/decomp-tools/decomp.py symbols` | `LAYOUT`, if the files' address ranges now cross |
| a real name turns up | rename it in `src/`, then `tools/decomp-tools/decomp.py symbols`; for an unwritten function, add it to `config/confirmed.txt` | |
| a name is proven wrong | add the address to `config/rejected.txt` with the reason, then `make refresh` | |
| `config/functions.tsv` lacks a function | give it a row (`tools/decomp-tools/decomp.py symbols --set`); if `make check` says `has no hash there`, add it to `config/starts.txt`, then `make proof` | `make check` fails until the manifest has it |
| a function becomes exact | delete its note; `make proof` records the match | `LINT`, naming the note |
| matched code outside the counted ranges | add the range to `CODE` in `tools/settings.py`, then `make refresh` | `make progress` prints `NOT COUNTED` |

## Rules for a contribution

Write source that plausibly is the original and compiles to identical code with VC8. No hacks: a function that
matches only with a banned form stays inexact, and is recorded so. These rules are for people and AI agents.

### Before you start

- Read [source-rules.md](source-rules.md) before you edit `src/`. It owns the source-form rules.
  [matching.md](matching.md) owns the matching loop, and [README.md](README.md) lists the other pages: open the one
  your task needs.
- Merge the current `main` into your branch, and look at the open pull requests, so you do not redo work. Then run
  `git submodule update --init`: `make proof` and the matching tools need it.
- Run a full `make match` once per clone. Before that, `make match FUNC=...` cannot check which global or callee you
  used.
- Work on a branch and open a pull request, ideally for one file or subsystem. Title it `area: what changed`, for
  example `menu: match the position getters`. CI compiles `src/` and checks every match without the game;
  [ci-checks.md](ci-checks.md) says what its messages mean.

### Decide or ask

- Decide matching questions yourself by the goal above, and say in the commit what you chose.
- Ask the owner first for: a new exception in `tools/settings.py` (`ASM`, `ALLOWED`, `LAYOUT_EXEMPT`) or
  `config/unchecked.tsv`, a raised ceiling in `config/oddscan-budget.json`, a rewrite of someone else's branch, or
  deleting files that you did not create.

### Names and types

- A name comes from evidence: a string, RTTI, a symbol of another release. Never invent a plausible one. A name the bytes
  contradict is wrong, whatever its source: leave the function out and write down why in `docs/functions/<addr>.md`.
- A related game's source being "exact" means it matches *its* game. Compare the disassembly with it before you trust it.
- Declare only the struct fields you have evidence for. After a change to a shared header, run a full `make match`.

### Before every commit

- `make proof` must pass for a change to source, `config/` or the tools. For a change to `src/`, `make check-source`
  must pass too: CI runs it. Commit `config/symbols.csv`, `matching.json`, the README numbers and `docs/badges/` as
  `make proof` writes them.
- Never lose a matched function silently, and never report a check as passed that you did not run.
- Commit through the hooks, never with `--no-verify`.
- A function that matches now must not keep a note that says it is stuck: delete the note, or keep what still holds
  and add `- [confirmed] matched: <what did it>`.

### Keep the repository small

- No tool or script for a one-off job: keep those outside the repository.
- No test files, harnesses or CI steps: `make match` and `make check` are the tests.
- No new documentation page, except a `docs/functions/<addr>.md` note. No session log, date, or count a command can
  print, in any document: they go stale at once. A new compiler finding goes into the shared notes (`notes/` of
  [decomp-tools](https://github.com/opensagadev/decomp-tools)), under the symptom it explains, with the function it was
  measured on.
- Never write to `res/`. Nothing from `res/`, `build/`, `src/lib/` or `ghidra/`, no game files, third-party
  binaries or disassembly, and nothing from leaked or confidential sources in a commit.
- Generated files in `config/` are written by `make refresh`, never by hand
  ([manifest.md](manifest.md#generated-and-committed)).
- Do not reformat or rename outside your task. Delete what your change makes dead.

### Commits

An AI agent ends every commit message with one co-author trailer that names its model, for example
`Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>`. The human stays the commit author.
