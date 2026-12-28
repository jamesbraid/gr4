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

Last read at 1852844a9a6d on 2026-12-28, against the QEMU `sgi-origami` model (commit `0adb7c17ae11`): the GL client question is
closed (a process can pass its own mode word; the shipped GL libraries do not), the command byte and status wait now
follow the shipped kernels and PROM, and no other software gap is open. Ten hardware-only gaps remain, each with what
would settle it in [behaviour.md](behaviour.md#still-unknown) and [dac-and-xmap.md](dac-and-xmap.md#still-unknown):

- power-on contents of the CMAP ports and entries, and of the DAC palette RAM and the XMAP;
- what command bit 1 does and whether the command port reads back;
- what the diagnostic read mode changes, whether a palette read steps the counter, and the true entry width;
- what main mode bits 11 and 12 and overlay bits 9:8 do, and which buffer a select bit shows;
- the XMAP revision value on E-series boards, and the byte lane of a byte write to the DAC address port.
