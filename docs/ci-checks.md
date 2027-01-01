# What CI checks

CI has no copy of the game. [build.yml](../.github/workflows/build.yml) runs these jobs side by side on every pull
request and every push to `main`, the same in every game (`.github/actions/check/` in decomp-tools). A pull
request that changes only documents compiles nothing:

| job, step | rule | run locally |
|---|---|---|
| `check (source)` | `src/` follows [.clang-format](../.clang-format) | `make fmt` fixes it, `make fmt-check` checks |
| `check (source)` | no more of the forms [source-rules.md](source-rules.md) bans than there are, float literals in their shortest form, and no clang-tidy finding | `make check-source` |
| `check (matches)` | every function that `matching.json` does not call `different` has the hash of the original's code ([how](manifest.md)), every variable that of its value, and the rules below hold | `make check` |
| `check (matches)`, `matching.json` | compiled and compared anew, it comes out as it is in the repository, and so do the README's numbers and `docs/badges/` | `tools/decomp-tools/decomp.py results` (also part of `make proof`) |
| `check (tools)` | with a stand-in for the original, the tools notice each wrong byte, callee and hash. Runs only when the version of decomp-tools changes | `tools/decomp-tools/decomp.py selfcheck` |
| `check (matches)`, `link` | the files link into one program, with stand-ins for what is missing | `make link` |

On a pull request, [matching-report.yml](../.github/workflows/matching-report.yml) also writes a comment with the
functions whose match changed, from `matching.json`.

## What `make check-source` prints

- `oddscan: ...`: a banned form is in more places than `config/oddscan-budget.json` allows.
  `tools/decomp-tools/decomp.py oddscan --list --class CLASS` lists them. Remove the new one. Raise the number only for a place
  the source rules allow, and say why in the commit. After removing old ones, `tools/decomp-tools/decomp.py oddscan --write-budget`
  lowers it.
- `floatlit: ...`: `tools/decomp-tools/decomp.py floatlit --fix` shortens the literals. The value stays the same.
- `FILE:LINE:COLUMN: error: ... [CHECK]`: a clang-tidy finding. Fix it; when the original has to be that way, write
  `// NOLINTNEXTLINE(CHECK): why` above it.

## What `make check` prints

- `DIFF <addr> <name>: not the original's bytes, ...`: `make match FUNC=0x<addr>` shows the difference; if a new
  function will not match, `make proof` records it as `different`.
- `DIFF ... no address for <name>`: `config/symbols.csv` has no row for something the function uses. `make proof` adds
  it when the rest of the function matches.
- `DIFF ... has no hash there`: nothing knows the function start. Add it to `config/starts.txt` and run `make proof`.
- `DATA <addr> <name>: ...`: a variable in `src/` has another first value, size or address than in the original.
- `LAYOUT ...`: the matched functions of two files interleave. `make brief FUNC=0x<addr>` names the file
  a function belongs in.
- `DUP ...`: the function or address is already defined at the place named. Edit that one; never give one
  address a second function.
- `LINT <file>: ...`: a rule about a file, listed here. The line says the fix.

## What `LINT` refuses

- Inline asm, `_emit`, `naked` and custom code sections in `src/`.
- `#line`, symlinks, odd file names, and includes from outside `src/` and the toolchain.
- A `docs/functions/` note for a function that matches now, unless a `[confirmed]` line in it says so.
