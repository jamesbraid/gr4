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
| reset values | Unknown: no source states a power-on value of any port or palette entry and software always writes before use; would be settled by a read of the ports on a board before the PROM writes them, or the chip data sheet |
| bring-up sequence | [Bring-up sequence](behaviour.md#bring-up-sequence) |
| interrupts | Not applicable: none of the colour map, the DAC or the XMAP has an interrupt line; the retrace interrupt comes from the video controller and the host interface |
| DMA and descriptor formats | Not applicable: all three are slaves on the display bus with no bus master and no descriptors; the host interface's display-bus DMA that can feed them is on the host interface page |
| byte order | [Byte order](dac-and-xmap.md#interrupts-dma-and-byte-order) |
| error behaviour | [Error behaviour](behaviour.md#error-behaviour) |
| timing and ordering | [Ordering rules and workarounds](behaviour.md#ordering-rules-and-workarounds) |
| revision differences | [Revision differences](behaviour.md#revision-differences) |
| software expectations (IRIX, PROM, Linux) | [Software expectations](behaviour.md#software-expectations) |
| pixel formats and arithmetic | [Gamma table](dac-and-xmap.md#gamma-table) |
| algorithms | Not applicable: table lookup and routing only, no computation beyond the gamma value packing described with the gamma table |
| errata and driver workarounds | [Ordering rules and workarounds](behaviour.md#ordering-rules-and-workarounds) |
| board wiring | [Board wiring](behaviour.md#board-wiring) |

Checklist: complete
