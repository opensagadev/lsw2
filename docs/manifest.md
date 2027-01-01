# How a match is checked, and the numbers

CI has no copy of the game, so it cannot compare our code with the original. `config/retail-hashes.csv` lets it
anyway: a hash of the original's bytes, for each function and variable. `make check` compiles `src/`, fills in every
address, and compares the hashes.

## What is in it

`address,size,sha256`, with the first 128 bits of the hash, for

- every length that a function of the game could have at each possible start. So a function that nobody has written yet
  already has its row, and some have more than one
- every variable that `src/` defines
- every string literal, float constant, import and thunk that `config/symbols.csv` names. An import has the hash of its
  name

It is written from the executable (`tools/decomp-tools/decomp.py retail`, a part of `make proof`). The rows of functions need only
the executable, `config/functions.tsv` and `config/starts.txt`, never `src/`. On a pull request CI also fails when a
hash that main has was altered, because the original never changes.

## What a pass proves

The function has exactly the original's bytes, addresses included, once it is linked where the original is. The
addresses come from `config/symbols.csv` and nowhere else. So loading the wrong global, calling the wrong function or a
wrong offset fails, and so does a name that has no address there. A variable has to hold the original's bytes in the
same way, the pointers in it included.

`config/symbols.csv` also has rows for what has no name in the source: string literals (`??_C@...`), float constants
(`__real@...`), imports (`__imp_...`), and the incremental-link thunks (`@ILT+N(NAME)`) through which the original calls
some functions. `tools/decomp-tools/decomp.py retail` keeps those up to date. It names a string or
constant only where the original has the same bytes, and `make check` compares each of them.

A hash only tells that something differs. `make match FUNC=0x...` shows what, with the executable.

If `make check` says `the original's could be N B` where `make match` says MATCH, the list of possible lengths is
wrong: fix `config/starts.txt`, or `starts()`/`ends()` in `tools/decomp-tools/annotated/hashes.py`, and run
`make proof`.

### Layout

The linker lays one source file out contiguously, so the matched functions of one `.cpp` must sit in one
address range that no other file's functions interleave with. Folded inlines and templates that land
elsewhere are listed with a measurement in `LAYOUT_EXEMPT` in `tools/settings.py`; an entry that no longer
interleaves is an error.

### Asm

"The compiler won't give me these bytes" is not a reason for asm: that function stays inexact in C.
The exception is a function that was asm in the game's own source, listed in `ASM` in
`tools/settings.py`. An entry pins one function by hash, and needs both of these:

- instructions or an order VC8 never generates from C, intrinsics included; a low score or many failed
  tries prove nothing
- source for it that is not the disassembly typed over

A header whose macros are such asm is pinned by hash in `ASM_MACROS`. Only functions in `ASM` may use them: the disc
protection's markers in `src/legoapi/protect.h` are the one case.

### Source nobody compares

`make check` refuses what could hide code from it: a preprocessor branch our build never compiles, a token
paste, a use of `__FILE__`, linker directives and all pragmas but a few. `config/unchecked.tsv` has a digest of each one
that is allowed. `tools/decomp-tools/decomp.py manifest allow` rewrites the file. A new line in it is an
exception like one in `ASM`: ask the owner first.

## What is counted

The code and the data of the original's file, those of the C runtime and DirectX included. **Exact match** is the share, by
size, that sits in functions and variables that are the original's byte for byte. One that is not exact counts nothing.
**Functions matched** is the same by count. **Fuzzy match** also counts the equal part of each one that is written but not exact:
its score in `matching.json`. Left out are the padding between functions and variables, and the tables that the linker makes.

`make proof` writes the numbers into the README; `make progress` prints how far the game's own functions are.

## Files

### Written by hand

| file in `config/` | what |
|---|---|
| `confirmed.txt`, `rejected.txt` | names of unwritten functions checked by hand, and names proven wrong |
| `symbols.csv` | the address of every function and variable, under its linker name ([rules](source-rules.md#names-and-addresses)); `tools/decomp-tools/decomp.py symbols` keeps it up to date |
| `starts.txt` | function starts that `tools/decomp-tools/decomp.py retail` cannot find by itself |
| `skip.txt` | addresses `make new` should not offer at random |

### Generated and committed

Never edited by hand. `make refresh` rebuilds them in this order; it needs the executable. Run it when an
input changed, read the diff, and commit it on its own.

| file | made from | by |
|---|---|---|
| `config/functions.tsv` | the exe (`make init`), or Ghidra's list of functions, if there is a Ghidra project | `tools/decomp-tools/decomp.py progress --functions` |
| `config/retail-hashes.csv` | exe, `functions.tsv`, `starts.txt`, the variables in `src/` | `tools/decomp-tools/decomp.py retail` (`make proof`) |
| `config/sagapc-names.csv` | only after `make reference`: exe, saga-pc, `confirmed.txt`, `rejected.txt`, `src/` | `tools/decomp-tools/decomp.py sagapc_match --names` |
| `docs/mapping/linkmap.md` | exe, `functions.tsv` | `tools/decomp-tools/decomp.py linkmap` |
| `config/sizes.tsv` | exe, `src/` | `tools/decomp-tools/decomp.py progress --refresh` |
| `matching.json`, the README numbers, `docs/badges/` | `config/retail-hashes.csv`, `config/symbols.csv`, `src/` | `tools/decomp-tools/decomp.py results` (`make proof`) |

The tools that look for a match also need to know where each operand of the original points. They write that into
`build/manifest.tsv` from the executable by themselves, and it is not committed.

`make ghidra-import` seeds Ghidra with the starts and sizes in `src/`, so `functions.tsv` and the hashes
follow matched code between two refreshes. That is why their diffs are read before they are committed.
`sizes.tsv` and `sagapc-names.csv` fall behind as `src/` moves; none of them can make a wrong
match pass.

## What it publishes

- In the clear: addresses, lengths and names.
- Hashed: the rest. A hash can be brute-forced only when few bytes are unknown, which means thunks, functions of a few
  instructions, small variables, constants and short strings.
