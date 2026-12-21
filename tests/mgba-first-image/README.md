# Controller input and continuous loop (experimental)

Based on the hardware-tested first-image integration. This branch adds the first PS3 controller mapping and removes the 600-frame automatic exit.

## Current controller mapping

| PS3 controller | GBA |
|---|---|
| Cross | A |
| Circle | B |
| Select | Select |
| Start | Start |
| D-pad | D-pad |
| L1 | L |
| R1 | R |
| Start + Select together | Exit emulator |

The mGBA core receives the active key mask through `core->setKeys(core, keys)` before each `runFrame`. The mapping uses mGBA's GBA key enum and PSL1GHT's `padData` button fields.

## Runtime changes

- Continuous loop; no automatic 600-frame timeout.
- VSync remains enabled.
- Sysutil exit callback remains enabled.
- Start + Select is the exit chord. The GBA Start and Select inputs are suppressed while both buttons are held together.
- Frame progress is logged every 600 emulated frames.

## Important limitations

This is a build candidate, not yet hardware-validated. The previous branch `integration/mgba-rsx-first-image` remains the known-good version that the user confirmed displays the animated Final Fantasy Tactics language-selection cursor.

No audio, save persistence, configurable controls, analog-stick mapping, or frame-rate measurement is implemented. Build success does not prove the new input mapping or long-running behavior works on the PS3.

Log: `/dev_hdd0/tmp/mgba_ps3_first_image.txt`.
