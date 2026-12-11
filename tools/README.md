# `/tools`

To use the script, ROM file must be placed in the root as `rmz3/baserom.gba`.

Scripts require Deno runtime installation.

```sh
rmz3/tools
      ├── common        # Common subroutine for /dev, /dumper, /misc
      ├── dev           # This directory contains the build scripts used when building rmz3.gba.
      ├── dumper        # This directory contains data dumpers for decompilation work.
      ├── scaninc       # from pret, see tools/scaninc/README.md
      ├── gbagfx        # from pret, see tools/gbagfx/README.md
      ├── preproc       # from pret, see tools/preproc/README.md
      ├── mid2agb       # from pret, midi音源をGBA用のアセンブリコードに変換するプログラム
      ├── wav2agb       # from pret, wav をGBA用の波形データ (.s / .bin) に変換するプログラム, see tools/wav2agb/README.md
      ├── misc          # Misc scripts useful for Decomp
      ├── encoding      # Parsers shared by the scripts below
      ├── ghidra        # Scripts that talk to Ghidra through GhidraMCP (http://127.0.0.1:8089)
      ├── permuter      # decomp-permuter setup for one function (setup.sh, compile.sh)
      ├── extract_func.ts       # Move one function out of an INCASM blob into asm/func/NAME.inc
      ├── extract_all_func.ts   # extract_func.ts for every function in one blob
      ├── rename.ts             # Rename a function across src/include/asm/data (and asm/func/NAME.inc)
      ├── rename_with_ghidra.sh # rename.ts plus the same rename in Ghidra
      ├── sibling_similarity.ts # For each NON_MATCH/NAKED function, find matched functions with a similar instruction sequence
      ├── git_push.sh           # make clean-code && make compare, then commit and push only if rmz3.gba matches
      ├── clang_format_staged.sh  # clang-format the staged .c/.h (called from a hook just before git commit)
      └── refresh-expected.sh   # Copy the matching build into expected/ (make compare runs it)
```

## For decomp

- `matt-kempster/m2c`: `uv tool install git+https://github.com/matt-kempster/m2c`
- `decomp-permuter`: `git clone https://github.com/simonlindholm/decomp-permuter` and set `DECOMP_PERMUTER` in your environment to the clone path. (e.g. `DECOMP_PERMUTER="$HOME/decomp-permuter"`)
