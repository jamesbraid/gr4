# mgras

Historic 3D Graphics Architecture for SGI Indigo2 (IP22/IP26/IP28) and Octane (IP30), also fitted in an XIO slot of the Origin 2000 and Origin 200 ([board identity](board-identity.md#octane-and-origin-attachment)).

Board-level words of the Impact graphics subsystem.

Also searched as: MGRAS, GR4, IMPACT, Impact graphics, SI, SSI, MXI, ESI, ESSI, EMXI, Solid Impact, High Impact, Maximum Impact, Octane graphics, HQ4 board words, `gfxinfo`, `hinv` graphics line, GIO ID `0x00050190`, board-version words `0x072408` and `0x072488`.

Source: driver and firmware readings.

[MGRAS.h](MGRAS.h) is the commented C description of the chip; the values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

## More in this directory

- [MGRAS antialiased points and lines](antialiasing.md)
- [IMPACT board facts from published documents](board-facts.md)
- [MGRAS board identity](board-identity.md)
- [What the Octane diagnostic's raster tests settle](ide-raster-tests.md)
- [Draw-buffer pointers, format files and the 32db visual](draw-buffer-pointers.md)
- [A second IMPACT board in the Indigo2's second GIO slot](indigo2-second-board.md)
- [IMPACT in an Origin 2000 XIO slot](origin-xio-slot.md)
- [Packed colour and the visual a console driver assumes](packed-colour.md)
- [MGRAS raster arithmetic reference](raster-reference.md)
- [What the PROM leaves in an IMPACT board](prom-handoff.md)
- [MGRAS two-engine boards](two-re.md)
- [MGRAS video and sync hooks](video-sync.md)
- [MGRAS visual buffers](visual-buffers.md)

## Used by

- [MGRAS display timing](../../software/kernel/display-timing.md)
- [MGRAS HQ4 host interface](../../software/kernel/hq4-host-interface.md)
- [MGRAS client controls: stipple, clip queries, colour-index lighting](../../software/opengl/client-controls.md)
- [MGRAS client command details](../../software/opengl/gl-command-details.md)
- [MGRAS client pixel reads](../../software/opengl/client-pixel-read.md)
- [MGRAS client float pixels](../../software/opengl/client-float-pixels.md)
- [What the stock X server writes to the raster engine](../../software/xsgi/captured-raster-writes.md)
- [HQ4 image writes: DMA and inline](../../software/kernel/hq4-image-write.md)
- [gr4 ioctl request statements](../../software/kernel/ioctl-requests.md)
- [MGRAS client selection and feedback](../../software/opengl/client-selection-feedback.md)
- [MGRAS GL command stream](../../software/opengl/gl-commands.md)
- [MGRAS pixel texture state](../../software/opengl/pixel-texture.md)
- [SGI Impact Graphics (MGRAS / GR4): TRAM Page Desynchronization & Corruption Analysis](../../software/opengl/tram-corruption-analysis.md)

## RAC control reset values

Each pixel processor has three Rambus interface (RAC) control registers, at raster indirect addresses `0x8000000`,
`0x9000000` and `0xa000000` with the pixel processor's number in bits 31:28. SGI's standalone diagnostic source lists their
bits with reset values (established as what the source states; no board read is held):

| Bits | Name | Reset |
|---|---|---|
| 2 | power up | 1 |
| 5 | reset | 1 |
| 7 | current control 1 enable | 1 |
| 21 | pre-initialise | 1 |
| 26:23 | receive select | `0100` |
| 30:27 | transmit select | `0100` |

The other named bits (stop, external byte enable, serial out, the current control field, scan, BIST, bypass, NACK error and
force byte enable) reset to 0. For bit 6 (current control 1 load) the source is unsure between 0 and a value loaded at
reset. The source puts the two select fields one bit lower, at 25:22 and 29:26, which would overlap force byte enable at
bit 22. Read one bit higher they agree with `0x222000a4`, the value the diagnostic restores after its walking-bit test, so
the positions in the table are inferred. The diagnostic also notes that the pixel processor's RAC registers later became
write-only.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers](registers.md#registers), the [HQ4 interrupt block and the raster-engine words](../../software/kernel/hq4-host-interface.md#interrupt-block), and the [GL command port](../../software/opengl/gl-commands.md#port-and-status-offsets) |
| reset values | Unknown: no held source gives reset state for the host interface, raster engine, texture engine or video controller, and the generated register reference leaves its reset column blank; would be settled by a register read on a board before any driver has run ([what the PROM leaves](prom-handoff.md#state-left-in-the-board)). The exceptions are the colour DAC, from its data sheet ([the DAC's power-on state](video-sync.md#8-the-dacs-power-on-state)), and the pixel processor's [RAC control registers](#rac-control-reset-values). A model needs no particular reset default: the PROM and kernel write the video timing, scanout pointers, colour map, DAC ramp and raster registers they use before the first frame ([state left in the board](prom-handoff.md#state-left-in-the-board), software expectation). |
| bring-up sequence | [What the PROM code does, in order](prom-handoff.md#what-the-code-does-in-order), then [default video bring-up](../../software/kernel/default-video-bringup.md#1-reset-mgrasreset-0x1334-and-0x1248) and [the context switch](../../software/kernel/hq4-host-interface.md#context-switch-transaction) |
| interrupts | [Interrupt sources](../../software/kernel/hq4-host-interface.md#interrupt-sources), [the retrace interrupt](../../software/kernel/hq4-host-interface.md#retrace-interrupt) and [where the packets go](../../software/kernel/hq4-host-interface.md#where-the-boards-interrupt-packets-go) |
| DMA and descriptor formats | [Host to board image write](../../software/kernel/hq4-image-write.md#host-to-board-image-write-the-sequence), [the transfer tables and the kick byte](../../software/kernel/host-transfer-tables.md#the-kick-byte-im_dma_cntl_stat) and [the client's read sequence](../../software/opengl/client-pixel-read.md#the-dma-read-in-the-order-the-client-writes-it) |
| byte order | [HQ3 and HQ4 byte order](../hq3/byte-order.md#short-answer) and [packed colour](packed-colour.md#byte-order) |
| error behaviour | [Status bits and waits](../../software/kernel/hq4-host-interface.md#status-bits-and-waits), [a command cut short](../../software/kernel/hq4-host-interface.md#a-command-cut-short) and [taking the board back after a crash](../../software/kernel/hq4-host-interface.md#taking-the-board-back-after-a-crash-or-a-lost-manager) |
| timing and ordering | [Swap and sync](video-sync.md#1-swap-and-sync), [the retrace period](../../software/kernel/display-timing.md) and [which colour buffer scanout shows](two-re.md#which-colour-buffer-scanout-shows) |
| revision differences | [Revision codes](board-identity.md#revision-codes) and [what the inventory word decodes to](board-identity.md#the-inventory-word-and-the-hinv-name) |
| software expectations (IRIX, PROM, Linux) | [The identity reads in the order IRIX makes them](board-identity.md#the-identity-reads-in-the-order-irix-makes-them), [the diagnostic's raster tests](ide-raster-tests.md#what-the-tests-do-not-settle) and [the GL client](../../software/opengl/gl-command-details.md#grades-and-sources) |
| pixel formats and arithmetic | [Raster arithmetic table](raster-reference.md#table), [packed colour](packed-colour.md#the-visual-word-by-word) and [visual buffers](visual-buffers.md#building-blocks) |
| algorithms | [Antialiased points and lines](antialiasing.md#lines) and [the two-engine row split](two-re.md#which-engine-draws-which-rows) |
| errata and driver workarounds | [PP1 errata and driver workarounds](../pp1/behaviour.md#errata-and-driver-workarounds), [the revision B pixel processor voltage-margin workaround](../pp1/behaviour.md#revision-differences); for the published documents, [Contradictions found in the published documents](board-facts.md#contradictions-found) and [board facts, open conflicts](visual-buffers.md#limits-and-open-conflicts) |
| board wiring | [Octane and Origin attachment](board-identity.md#octane-and-origin-attachment), [Origin XIO slot](origin-xio-slot.md#what-the-manuals-say), [the monitor's I2C controller](video-sync.md#23-the-monitors-i2c-controller) and [the second GIO slot](indigo2-second-board.md#naming-three-numberings-for-one-slot) |

Unknown: what bit 7 of the DMA kick byte changes. The two transfer pages name it differently ([unconditional start](../../software/kernel/host-transfer-tables.md#the-kick-byte-im_dma_cntl_stat), [conditional start](../../software/kernel/hq4-image-write.md#host-to-board-image-write-the-sequence)). A transfer starts either way: the IRIX 6.5.7 standalone diagnostic's DMA tests send the bit clear (and annotate that value as an unconditional start, which reads against the first name), while kernel and client bytes have it set (software expectation). So a model can start on the run bit alone. One transfer run on a board with the bit each way would settle what else it does.

Checklist: complete

## Cold read

Last read at ef5955ff4840 on 2026-12-28: 3 gaps fixed, 2 hardware-only, 11 model approximations listed below.

- Reset: host, raster, texture, video and pixel-processor state starts cleared; the DAC gets pixel mask 0xff and an identity gamma ramp.
- PP1SELECT is stored but does not route; all four pixel processors share one XMAP register file.
- SSI and ESSI run the Maximum engine, with texture those boards do not report.
- Plain SSI reports product 2; captured two-engine boards print 3.
- E-series boards run the first-generation engine.
- An idle HQ status reads 0x53, with no source for bit 6; FIFO, bus and DMA status read 0.
- FIFO, HQ program, DMA and privilege error interrupts are never raised.
- The swap interrupt is raised when earlier draws finish; the board's timing is unknown.
- Timing files with PLL control bit 2 set get a halved pixel clock, which the pages call unknown.
- The GE program is never run; TRAM layout, filtering and most unfitted raster arithmetic are the engine's own.
- Device 15, the monitor's I2C controller, is bytes that read back as written: the kernel's probe passes with no
  controller or monitor behind it.
