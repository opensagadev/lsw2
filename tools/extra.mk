# The targets that only this game has. tools/decomp-tools/annotated/game.mk includes this file.

# the same code with a console and a PDB: build/LegoStarWarsII_debug.exe (docs/game.md)
Debug:
	tools/decomp-tools/decomp.py link --build Debug

clean: clean-debug
clean-debug:
	rm -rf build/Debug build/LegoStarWarsII_debug.*

.PHONY: Debug clean-debug
