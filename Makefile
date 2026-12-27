# docs/workflow.md has the everyday targets, docs/setup.md the tools.

# --- inputs ------------------------------------------------------------------
# make init (README.md) wrote these files. The exe is the build we match
GAME_EXE    := $(shell sed -n 's|.*  res/orig/||p' config/checksum.sha1)
GAME_NAME   := $(shell sed -n 's/^  "name": "\(.*\)",$$/\1/p' config/game.json)
EXE         ?= res/orig/$(GAME_EXE)
SHA1SUM     ?= sha1sum

# --- compiler (make vc8) -----------------------------------------------------
TOOLCHAIN ?= build/tools
# its folder there, for the compiler that config/game.json names
MSVC      = $(shell python3 tools/settings.py)
VC8       ?= $(TOOLCHAIN)/$(MSVC)
WINSDK6   ?= $(TOOLCHAIN)/$(MSVC)/PlatformSDK

# =============================================================================
all: build

build: link

# link src/ into build/$(GAME_EXE). What src/ still lacks gets a stand-in, so it starts but does not play
link:
	tools/decomp.py link

# what `make link` made and compiled; the compiler and the downloads stay
clean:
	rm -f build/*.obj build/*.d build/*.lib build/$(GAME_EXE) build/$(basename $(GAME_EXE)).map

# before every commit: format, update config/symbols.csv, check against the hashes
# as CI does (matching.json), compare with the exe, and write the numbers into
# README.md and docs/badges/
proof:
	@$(MAKE) --no-print-directory fmt
	tools/decomp.py symbols
	tools/decomp.py retail
	tools/decomp.py results
	tools/match.py > build/match.log 2>&1 || { grep -E "^(DIFF|MISS|  wrong)" build/match.log || tail -20 build/match.log; exit 1; }
	@tail -1 build/match.log
	tools/progress.py --readme

# is the exe in res/orig/ the right one?
verify:
	$(SHA1SUM) -c config/checksum.sha1

# compile every function in src/ and diff it against the original (FUNC=0x... for one)
match:
	tools/match.py $(FUNC)

# check src/ against config/retail-hashes.csv, as CI does (no exe needed): this is the
# judge (docs/manifest.md). BASE=FILE, an older one: its hashes must be unchanged
check:
	@[ -z "$(BASE)" ] || tools/decomp.py retail --base "$(BASE)"
	tools/manifest.py verify -s

# the whole listing of one function, side by side, also when it matches
diff:
	@test -n "$(FUNC)" || { echo 'Usage: make diff FUNC=0x00401060'; exit 2; }
	tools/match.py -v $(FUNC)

# clang-format every file under src/ (.clang-format pins the style)
fmt:
	find src -path src/lib -prune -o \( -name "*.c" -o -name "*.cpp" -o -name "*.h" \) -exec clang-format -i {} +

# fail if anything under src/ is not formatted (CI runs this)
fmt-check:
	find src -path src/lib -prune -o \( -name "*.c" -o -name "*.cpp" -o -name "*.h" \) -exec clang-format --dry-run -Werror {} +

# the checks of the source: format, clang-tidy (.clang-tidy), and no more of the forms
# docs/source-rules.md bans than config/oddscan-budget.json allows. CI runs this one too
check-source: lint check-scans

lint: fmt-check
	tools/decomp.py tidy

check-scans:
	tools/decomp.py oddscan --check
	tools/decomp.py floatlit --check

# start a function (FUNC=0x... or a random easy todo): pick its file, insert
# saga's body (or a TODO), try to match
new:
	tools/decomp.py new $(or $(FUNC),random) $(NAME)

# the todo functions most ready to match, and why (N=15)
next:
	tools/decomp.py brief --next $(N)

# everything known about one function before you start (FUNC=0x...)
brief:
	tools/decomp.py brief $(FUNC)

# fetch + verify the compiler of config/game.json, the August 2007 DirectX SDK and wibo, which runs
# the compiler, into $(TOOLCHAIN)/
vc8:
	python3 tools/decomp-tools/vc8/setup.py $(TOOLCHAIN) $(MSVC) dxsdk wibo
	python3 tools/decomp-tools/vc8/casefold.py $(TOOLCHAIN) src

# print progress. Reads tracked files only: the same numbers with or without
# an exe
progress:
	tools/progress.py

# build/todo.md: every named function that is not matched yet, by subsystem
todo:
	tools/progress.py --todo

# with the exe: regenerate every tracked file that is derived from it, from
# ghidra's dump or from src/ (docs/manifest.md has the list). No change
# afterwards = nothing was stale; otherwise commit what changed
refresh: verify
	@mkdir -p build
	@if [ -f "$(STATS)" ]; then tools/progress.py --functions "$(STATS)"; \
	 else echo "refresh: no $(STATS) (make ghidra-import), config/functions.tsv left as it is"; fi
	tools/decomp.py retail
	@if [ -d build/reference/saga-pc ]; then tools/decomp.py sagapc_match --names; \
	 else echo "refresh: no build/reference/saga-pc (make reference), its names left as they are"; fi
	tools/decomp.py linkmap > build/linkmap.md && mv build/linkmap.md docs/mapping/linkmap.md
	tools/progress.py --refresh
	tools/decomp.py results
	tools/progress.py --readme
	@git status --short -- config docs README.md matching.json

# once per clone: pre-commit hook (format + match check) and a submodule that
# follows pull/checkout
hooks:
	git config core.hooksPath tools/hooks
	git config submodule.recurse true

# only for a game on the engine of the LEGO games: saga-pc and saga, to port from.
# Fetches their newest source, again on every run
reference:
	@for name in saga-pc saga; do \
	   dir=build/reference/$$name; \
	   [ -d $$dir/.git ] || git init -q $$dir || exit 1; \
	   git -C $$dir fetch -q --depth 1 https://github.com/opensagadev/$$name HEAD && \
	   git -C $$dir checkout -q --detach FETCH_HEAD && \
	   echo "$$dir: $$(git -C $$dir log -1 --format='%h %s')" || exit 1; \
	 done

# how clangd and other editors read src/, into build/compile_commands.json
editor:
	tools/decomp.py editor

# once, in a new repository from the template: EXE is the original program, NAME a short
# name for the project, TITLE the game's full name (README.md). COMPILER=vc71 or another name in
# tools/decomp-tools/vc8/compilers.py, where the exe does not say it right
init:
	@[ -f tools/init.py ] || { echo 'init: this repository has its game already'; exit 1; }
	@[ -n "$(NAME)" ] && [ "$(EXE)" != "res/orig/$(GAME_EXE)" ] || { echo 'Usage: make init EXE=/path/to/Game.exe NAME=SHORTNAME TITLE="Full name" [COMPILER=NAME]'; exit 2; }
	env -u EXE python3 tools/init.py "$(EXE)" "$(NAME)" --title "$(TITLE)" $(if $(COMPILER),--compiler "$(COMPILER)")

# the shared tools, where the clone came without them. A copy that never had the submodule gets the newest
submodule:
	@[ -f tools/decomp-tools/vc8/setup.py ] || { \
	   git ls-files --error-unmatch tools/decomp-tools >/dev/null 2>&1 \
	   || { rmdir tools/decomp-tools 2>/dev/null; git submodule add --force -b latest https://github.com/opensagadev/decomp-tools tools/decomp-tools; }; \
	   git submodule update --init tools/decomp-tools; }

# once per clone: the shared tools, the hooks, the compiler, the SDK and wibo, and the Python packages of
# tools/requirements.txt, into .venv/ unless a virtual environment is active
setup: submodule hooks
	@$(MAKE) --no-print-directory vc8
	[ -n "$$VIRTUAL_ENV" ] || python3 -m venv .venv
	$${VIRTUAL_ENV:-.venv}/bin/python3 -m pip install -q -r tools/requirements.txt
	$${VIRTUAL_ENV:-.venv}/bin/python3 tools/decomp.py editor
	@[ -n "$$VIRTUAL_ENV" ] || echo "setup: now run: . .venv/bin/activate"

# --- ghidra: make ghidra-import, ghidra-sync, ghidra and fid -----------------
GAME_MODULE := $(GAME_NAME)
GAME_VERIFY := verify
-include tools/decomp-tools/annotated/ghidra/ghidra.mk

.PHONY: all build link clean init verify proof check progress todo refresh hooks new next brief match diff fmt fmt-check check-source lint check-scans submodule vc8 setup reference editor
