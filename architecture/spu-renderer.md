# SPU renderer architecture from ps3gba

Audit date: 2026-12-20  
Reference implementation: [Khoxle21/ps3gba](https://github.com/Khoxle21/ps3gba).

## What the code actually does

The renderer is a split pipeline, not a generic GPU renderer:

1. The PPU runs mGBA and attaches an `mVideoLogger` proxy renderer to each emulator instance.
2. mGBA emits video-state changes (registers, palette, OAM, VRAM and scanline/frame events) into a byte ring buffer owned by that player's PPU-side `spu_renderer`.
3. The PPU publishes the ring's write position with a memory-ordering barrier.
4. A dedicated SPU thread consumes that stream, replays it through mGBA's software renderer compiled for SPU, and DMA-copies completed scanlines into the player's framebuffer.
5. The PPU waits for bounded outstanding work at frame boundaries and can mark an SPU renderer dead after a timeout rather than waiting forever.

Relevant files:
- PPU side: `source/spu_render.c`
- SPU worker: `spu/render.c`
- Shared protocol/state: `include/spu_render.h`
- Build integration: `Makefile`

## Key implementation details

- The PPU-side logger implements `writeData`, `readData` and `postEvent`; reads are unsupported because only the SPU consumes the stream.
- The ring is published at scanline/frame boundaries and selected output events. The producer wraps the ring and checks free capacity before writing.
- Shared control/status/ring/frame memory is allocated with 128-byte alignment to satisfy efficient MFC DMA requirements.
- The implementation uses one SPU thread per player slot. The source initializes six SPUs and allocates one worker for each configured player slot; the project documentation says four slots are used, leaving two SPUs available.
- The SPU local store is only 256 KiB. The Makefile compiles the SPU renderer with `-Os`, function/data sections and linker garbage collection, and explicitly defines big-endian behavior.
- The SPU worker keeps local copies of VRAM, palette and OAM plus renderer state; it does not hold a second full GBA machine.
- The PPU tracks time spent waiting for the SPU and reports stream size, worker busy/idle time and frame mismatches in a diagnostic mode.
- A check mode can draw the same frame on PPU and SPU and compare the resulting framebuffers. This is a valuable correctness oracle before making the SPU renderer the only renderer.

## Important engineering lessons

### This is a specialized optimization

The SPU is not being asked to emulate the ARM7TDMI CPU. It replays video updates and performs the pixel renderer's work. The PPU remains responsible for CPU emulation, scheduling, frontend and coordination.

For our port, this means the first milestone should be a correct PPU software renderer. The SPU renderer is a later optimization, not a prerequisite for booting games.

### Transfer and synchronization costs matter

The producer serializes video state into a ring; the consumer must keep up and DMA output lines. This introduces:
- ring-buffer sizing and overflow handling;
- memory barriers and producer/consumer visibility;
- DMA alignment and transfer-size restrictions;
- backpressure and frame-end waiting;
- SPU worker lifecycle and failure handling;
- framebuffer lifetime rules when a game is reset, switched or unloaded.

A naive copy of the SPU worker without the PPU-side protocol would not work.

### RPCS3 is not a substitute for hardware validation

The reference code has explicit timeouts because RPCS3 compiles SPU code on first use and may pause for much longer than real hardware. The project's performance notes report both RPCS3 and hardware measurements, but those results are not independently reproduced by this project.

### Cell resource budget

The PS3 has six usable SPUs for this application according to the reference implementation's setup. One SPU per player slot means the renderer competes for a finite pool; four active renderers leave two SPUs for other work. This design should be benchmarked against a single PPU renderer at 1, 2 and 4 instances rather than assumed to scale linearly.

## Recommended implementation order for mGBA-to-PS3

1. Build and run mGBA's software renderer on the PPU.
2. Validate pixel format, endianness, frame pacing and framebuffer ownership.
3. Add a PPU-side video logger and a diagnostic stream recorder.
4. Implement a host-side replay harness so the protocol can be tested without PS3 hardware.
5. Only then port the SPU worker and DMA path.
6. Keep a runtime PPU fallback and a PPU-vs-SPU frame comparison mode.
7. Benchmark one, two and four emulator instances; measure PPU time, SPU busy time, wait time, ring bytes/frame and frame mismatches.

## Project decision

**Do not make SPU rendering part of the first playable milestone.** First establish an accurate, maintainable PPU path and a reproducible build. The SPU design is a credible later performance path because it offloads the software video renderer rather than moving the entire emulation core, but it adds enough synchronization and DMA complexity that it should be justified by measurements.
