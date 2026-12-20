# ps3gba: submodules and build integration

Audit date: 2026-12-20  
Reference: [Khoxle21/ps3gba](https://github.com/Khoxle21/ps3gba), branch `main` at tree `b74ff2af10735d99917870577eeb076e14051628`.

## Exact mGBA dependency

The reference repository declares:

```ini
[submodule "third_party/mgba"]
    path = third_party/mgba
    url = https://github.com/mgba-emu/mgba.git
    ignore = dirty
```

The git tree records `third_party/mgba` as a gitlink (mode `160000`) at:

- Repository: [mgba-emu/mgba](https://github.com/mgba-emu/mgba)
- Pinned commit: `52de910807c0178d6cfb088aa350952569e8f08f`

This is the source baseline against which the six local patches must be evaluated. Do not silently substitute the current upstream default branch: first compare the pinned revision with the intended update and rerun the patch/test audit.

## Build pipeline found in source

1. `build.sh` applies `patches/mgba/*.patch` to the submodule. It first checks whether each patch is already applied (reverse-check), then applies it if needed. A failed patch aborts the build.
2. `build.sh` launches the `ps3gba-toolchain` Docker image.
3. CMake builds mGBA as `LIBMGBA_ONLY=ON`, with the PSL1GHT toolchain file and the definitions `COLOR_16_BIT`, `COLOR_5_6_5`, and `ENABLE_VFS_FD`.
4. The PSL1GHT Makefile links the application against `libmgba`, Tiny3D, Cairo/Pixman, FreeType, PNG/zlib and PS3 system libraries.
5. A separate SPU compile step builds `spu/render.c` together with selected mGBA software-renderer sources, then embeds the stripped SPU ELF as an object in the PPU executable.
6. The Makefile produces ELF/SELF and PKG outputs. Its comments explicitly distinguish an RPCS3 SELF with a writable/executable segment from the plain R-X SELF packaged for real hardware.

## Build requirements and implications for this project

- This is not a normal Windows CMake build. The target compilers are PSL1GHT's `ppu-gcc` and `spu-gcc`, and the build expects `PS3DEV`, `PSL1GHT`, and `PORTLIBS`.
- The checked-in build script assumes Docker and an image named `ps3gba-toolchain`; the Dockerfile and image construction must be audited before adopting it.
- For our Windows-only workflow, treat Docker as an implementation detail to investigate, not as an already-approved prerequisite. A native Windows host may still invoke a compatible cross-toolchain through a controlled shell, but path conventions, shell utilities, compiler binaries and environment variables must be verified.
- The SPU compiler is a separate target compiler. A successful PPU compile does not prove the SPU renderer can be built.
- The build's mGBA compile flags are exported back into the app build because the code depends on matching structure layouts. Reusing the library with mismatched defines is unsafe.

## Repository inventory relevant to the port

The reference tree includes:
- `source/jit/`: PPC JIT implementation (`jit.c`, `translate.c`, `memory.c`, `check.c`).
- `source/spu_render.c` and `spu/render.c`: PPU/SPU renderer split.
- `include/spu_render.h`: shared PPU/SPU protocol structures.
- `tests/jitprobe/`, `tests/mgba_exact/`, `tests/patch/`, `tests/rfu/`: targeted test harnesses.
- `tools/jitprobe.sh`, `tools/jitcheck.sh`, `tools/mgba_exact.sh`, `tools/patch_test.sh`, `tools/rpcs3.sh`, `tools/ps3.sh`: diagnostics and run scripts.

## Confidence labels

- **Verified from repository metadata/source:** submodule URL and SHA, build commands, compiler split, source file inventory, and Makefile link configuration.
- **Developer-reported, not independently reproduced here:** hardware performance, HEN compatibility, JIT memory behavior, and test pass counts documented in the reference repository.
- **Not established:** that this build can be reproduced on our Windows PC, that a current upstream mGBA revision accepts all patches, or that our own PS3 has run this code.
