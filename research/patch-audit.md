# Audit of ps3gba's six mGBA patches

Audit date: 2026-12-20  
Base: mGBA submodule commit `52de910807c0178d6cfb088aa350952569e8f08f` in [Khoxle21/ps3gba](https://github.com/Khoxle21/ps3gba).

This is a source-level review of patch headers, changed paths and implementation hunks. It is not a fresh execution of the upstream test suites.

## Summary

| Patch | Files touched | Main purpose | Initial disposition |
|---|---|---|---|
| `dma-fast-path.patch` | `src/core/timing.c`, `src/gba/dma.c` | Batch eligible DMA units without changing timing/event semantics | Port only after cycle-exact regression tests |
| `lockstep-clock.patch` | `src/gba/sio/lockstep.c` | Initialize cable coordinator from lockstep time | Relevant if multiplayer/link support is in scope |
| `patch-formats-big-endian.patch` | `src/util/patch-ips.c`, `src/util/patch-ups.c` | Read patch fields in file byte order on big-endian PPC; correct IPS output sizing | High-priority PS3 correctness fix |
| `proxy-register-masks.patch` | `src/gba/extra/proxy.c` | Apply GBA video register masks in proxy renderer | Required for equivalence of proxy/SPU path |
| `shared-rom.patch` | `src/gba/cart/gpio.c`, `src/gba/memory.c` | Avoid per-player ROM copies and model GPIO registers in cartridge state | High-impact memory optimization; audit hardware edge cases |
| `skip-sound-samples.patch` | GB/GBA audio headers and implementations | Add a controllable path to skip sample production | Optional optimization; preserve normal audio path |

## Per-patch findings

### 1. DMA fast path

The patch adds a batched path for eligible DMA transfers between ordinary memory regions. The patch description says it preserves the individual loads/stores, cycle accounting and event timing while avoiding repeated DMA selection and event rescheduling for every unit. It also changes `mTimingTick` to re-read `timing->masterCycles`, because the DMA event itself can advance the clock.

**Risk:** DMA is timing-sensitive. A fast path must not bypass MMIO side effects, channel priority, repeat/reload behavior, bus timing, or events that become due mid-transfer.

**Recommendation:** do not copy it as a general-purpose memcpy optimization. First build a differential harness that runs pristine mGBA and patched mGBA against the same ROM/input sequence and compares CPU state, memory, cycles and event traces. Retain a conservative fallback for IO/unsafe address ranges.

### 2. Lockstep clock

The patch changes the coordinator's initial cycle assignment in `_reconfigPlayers` from the driver's raw timing value to `GBALockstepTime(player)`.

The stated failure mode is a GBA left alone on a link cable: the coordinator could be initialized from a raw clock instead of the player's lockstep clock, causing a newly attached peer to wait an excessive interval.

**Recommendation:** relevant to a multi-instance emulator, but not necessary for a first single-player milestone. Test attach/detach, one-player idle periods, player reordering and repeated reconnects.

### 3. Big-endian patch formats

The patch changes IPS and UPS/BPS parsing so file-format fields are read bytewise in their specified big-endian or little-endian order rather than relying on native integer representation. It also changes IPS output sizing so the output follows the actual furthest record instead of an unconditional 16 MiB allocation/size assumption.

**Recommendation:** high priority for PS3 because Cell/PPC is big-endian. Test IPS, UPS and BPS with known-good fixtures, including checksum failures, truncated files, expansion, shrinkage, maximum offsets and ROMs above 16 MiB. Keep format endianness separate from host endianness.

### 4. Proxy register masks

The patch adds masks for BLDCNT, BLDALPHA, BLDY, WININ and WINOUT in the GBA proxy renderer's register-write path. The intended result is that values stored by the proxy path match the behavior of mGBA's software renderer and the GBA hardware, including BLDY clamping.

**Recommendation:** important if the renderer is driven through mGBA's video logger/proxy. Add register-level tests that feed out-of-range values through both the normal software renderer and proxy renderer, then compare observable register state and rendered output.

### 5. Shared ROM

The patch changes GPIO handling so RTC/GPIO register state is held in cartridge state rather than written back into the ROM image, and changes memory mapping so multiple players running the same game can share a read-only ROM mapping. It also removes an AGB-print mapping from the ROM path.

**Recommendation:** potentially valuable on PS3's constrained memory budget, especially for multiple instances and large ROMs. It is also the broadest semantic change: test RTC carts, GPIO direction/read/write behavior, AGB Print, ROM overlays, save states, patch application and simultaneous instances. Sharing must be keyed by immutable ROM identity and patch state; never share a mutable patched image accidentally.

### 6. Skip sound samples

The patch adds a `skipSamples` state and an API to control it in GB and GBA audio implementations. This is an explicit switch, not a replacement for normal audio synthesis.

**Recommendation:** optional. It may be useful for muted/background instances or when measuring CPU cost, but should not be enabled by default. Validate timing side effects: skipping sample output must not stop channel timers, frame sequencer, FIFO/DMA requests, or audio register behavior.

## Porting decision

1. Recreate the pinned baseline first.
2. Apply and test the big-endian patch independently.
3. Add proxy register masks only when the proxy/video-logger renderer is enabled.
4. Evaluate shared ROM behind a feature flag with multiple-instance tests.
5. Treat DMA batching as a performance experiment gated by cycle-exact differential tests.
6. Include lockstep and audio-sample control only when those features are implemented in our frontend.

Do not import all six patches as one opaque bundle. Each should be an independently reviewable commit with its own test evidence.

## Evidence limits

The patch descriptions mention extensive tests, including a large frame-count comparison for DMA and big-/little-endian patch tests. Those are claims recorded in the upstream project. This audit has not rerun them and does not certify those results.
