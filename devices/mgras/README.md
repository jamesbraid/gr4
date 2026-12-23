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

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers](registers.md#registers), the [HQ4 interrupt block and the raster-engine words](../../software/kernel/hq4-host-interface.md#interrupt-block), and the [GL command port](../../software/opengl/gl-commands.md#port-and-status-offsets) |
| reset values | Unknown: no held document gives reset state for the host interface, raster engine, texture engine, video controller or pixel processor, and the generated register reference leaves its reset column blank; would be settled by a register read on a board before any driver has run ([what the PROM leaves](prom-handoff.md#state-left-in-the-board); the colour DAC's own power-on state is the exception, given by its data sheet in [the DAC's power-on state](video-sync.md#8-the-dacs-power-on-state)). A model needs no particular reset default: the PROM and kernel write the video timing, scanout pointers, colour map, DAC ramp and raster registers they use before the first frame ([state left in the board](prom-handoff.md#state-left-in-the-board), software expectation). |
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
| errata and driver workarounds | [Contradictions found in the published documents](board-facts.md#contradictions-found) and [board facts, open conflicts](visual-buffers.md#limits-and-open-conflicts) |
| board wiring | [Octane and Origin attachment](board-identity.md#octane-and-origin-attachment), [Origin XIO slot](origin-xio-slot.md#what-the-manuals-say) and [the second GIO slot](indigo2-second-board.md#naming-three-numberings-for-one-slot) |

Checklist: complete

## Cold read

Last read at b8f5c39b8ed9 on 2026-12-23: 0 gaps fixed, 1 hardware-only, 1 model approximations listed below. Partial: same-directory pages (13, including two-re.md, video-sync.md, board-identity.md, prom-handoff.md, registers.md) not read; cross-directory software pages not followed.

- Power-on state of the host interface, raster, texture, video and pixel-processor registers: the model starts them at zero and relies on the PROM writes.
