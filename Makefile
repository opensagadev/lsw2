# The commands are in tools/decomp-tools/annotated/game.mk; docs/workflow.md has the everyday ones, docs/setup.md the tools.
include tools/decomp-tools/annotated/game.mk

# the shared tools, where the clone came without them. A copy that never had the submodule gets the newest
tools/decomp-tools/annotated/game.mk:
	git ls-files --error-unmatch tools/decomp-tools >/dev/null 2>&1 \
	  || { rmdir tools/decomp-tools 2>/dev/null; git submodule add --force -b latest https://github.com/opensagadev/decomp-tools tools/decomp-tools; }
	git submodule update --init tools/decomp-tools
