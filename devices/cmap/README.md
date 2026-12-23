# cmap

Colormap ASICs (CMAP0, CMAP1), TrueColor RAMDAC, and XMAP Display Router for SGI Impact (GR4).

Also searched as: CMAP0, CMAP1, colormap, colour map, palette, CLUT, RAMDAC, TrueColor DAC, ADV7160, ADV7161, ADV7162, gamma table, gamma ramp, XMAP, window router, window ID (WID, DID) mode file, display bus (DCB) device, `MgrasInitCMAP`, `MgrasInitDac`, `MgrasInitXMAP`, the diagnostic's cmap, dac and xmap tests, MGRAS, IMPACT, GR4, Solid, High and Maximum Impact.

[CMAP.h](CMAP.h) is the commented C description of the chip.

[registers.md](registers.md) is the graded register map, generated from `registers.toml`.

## More in this directory

- [CMAP colour map behaviour](behaviour.md): palette addressing, bring-up, ordering workarounds, revisions and errors.
- [DAC and XMAP behaviour](dac-and-xmap.md): the DAC's identity, start-up, gamma table and blanking; the XMAP's registers, buffer select and mode files.

## Used by

- [MGRAS HQ4 host interface](../../software/kernel/hq4-host-interface.md)

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers](registers.md#registers) |
| reset values | Unknown: no held source states the power-on contents of the colour map ports and entries or of the XMAP (the DAC's are in [DAC power-on state and palette access](dac-and-xmap.md#dac-power-on-state-and-palette-access-data-sheet), and the software side is in [Reset values](behaviour.md#reset-values)); would be settled by a read of the ports on a board before the PROM writes them, or by the CMAP and XMAP chip data sheets |
| bring-up sequence | [Bring-up sequence](behaviour.md#bring-up-sequence) |
| interrupts | [Interrupts, DMA and byte order](dac-and-xmap.md#interrupts-dma-and-byte-order) |
| DMA and descriptor formats | [Interrupts, DMA and byte order](dac-and-xmap.md#interrupts-dma-and-byte-order) |
| byte order | [Byte order](dac-and-xmap.md#interrupts-dma-and-byte-order) |
| error behaviour | [Error behaviour](behaviour.md#error-behaviour) |
| timing and ordering | [Ordering rules and workarounds](behaviour.md#ordering-rules-and-workarounds) |
| revision differences | [Revision differences](behaviour.md#revision-differences) |
| software expectations (IRIX, PROM, Linux) | [Software expectations](behaviour.md#software-expectations) |
| pixel formats and arithmetic | [Gamma table](dac-and-xmap.md#gamma-table) |
| algorithms | [Which entries a pixel selects](behaviour.md#which-entries-a-pixel-selects) |
| errata and driver workarounds | [Ordering rules and workarounds](behaviour.md#ordering-rules-and-workarounds) |
| board wiring | [Board wiring](behaviour.md#board-wiring) |

Checklist: complete

## Cold read

Last read at b8f5c39b8ed9 on 2026-12-23: 4 gaps fixed, 10 hardware-only, 0 model approximations listed below. Partial: the caller that fills the 36-byte display-ID records behind main mode bits 11 and 12 (see dac-and-xmap.md, main mode words) was not located in the held X server objects.
