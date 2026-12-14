# mgras

Historic 3D Graphics Architecture for SGI Indigo2 (IP22/IP26/IP28) and Octane (IP30).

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
| reset values | Unknown: no held document gives reset state for the host interface, raster engine, texture engine, video controller or pixel processor, and the generated register reference leaves its reset column blank; would be settled by a register read on a board before any driver has run ([what the PROM leaves](prom-handoff.md#state-left-in-the-board); the colour DAC's own power-on state is the exception, given by its data sheet in [the DAC's power-on state](video-sync.md#8-the-dacs-power-on-state)) |
| bring-up sequence | [What the PROM code does, in order](prom-handoff.md#what-the-code-does-in-order), then [default video bring-up](../../software/kernel/default-video-bringup.md#1-reset-mgrasreset-0x1334-and-0x1248) and [the context switch](../../software/kernel/hq4-host-interface.md#context-switch-transaction) |
| interrupts | [Interrupt sources](../../software/kernel/hq4-host-interface.md#interrupt-sources), [the retrace interrupt](../../software/kernel/hq4-host-interface.md#retrace-interrupt) and [where the packets go](../../software/kernel/hq4-host-interface.md#where-the-boards-interrupt-packets-go) |
| DMA and descriptor formats | [Host to board image write](../../software/kernel/hq4-image-write.md#host-to-board-image-write-the-sequence), [the transfer tables and the kick byte](../../software/kernel/host-transfer-tables.md#the-kick-byte-im_dma_cntl_stat) and [the client's read sequence](../../software/opengl/client-pixel-read.md#the-dma-read-in-the-order-the-client-writes-it) |
| byte order | Unknown: what the host and display-bus endian bits do and what the formatter's non-zero endian modes do; would be settled by a capture with each bit cleared or the HQ4 chip documentation ([HQ3 and HQ4 byte order](../hq3/byte-order.md#short-answer), [packed colour](packed-colour.md#byte-order)) |
| error behaviour | Unknown: what the board does with a command cut short, and whether a shorter take-back order than the whole chain works; would be settled by the host-interface microcode's handling of a command header or a fault-injection run on a board ([status bits and waits](../../software/kernel/hq4-host-interface.md#status-bits-and-waits), [a command cut short](../../software/kernel/hq4-host-interface.md#a-command-cut-short), [taking the board back after a crash](../../software/kernel/hq4-host-interface.md#taking-the-board-back-after-a-crash-or-a-lost-manager)) |
| timing and ordering | Unknown: whether a buffer flip latches at the next retrace, the polarity of the blackout bit and of the genlock bit, and the eye shown per field in stereo; would be settled by the video controller specification or a scope capture on a board ([swap and sync](video-sync.md#1-swap-and-sync), [the retrace period](../../software/kernel/display-timing.md), [which colour buffer scanout shows](two-re.md#which-colour-buffer-scanout-shows)) |
| revision differences | [Revision codes](board-identity.md#revision-codes) and [what the inventory word decodes to](board-identity.md#the-inventory-word-and-the-hinv-name) |
| software expectations (IRIX, PROM, Linux) | [The identity reads in the order IRIX makes them](board-identity.md#the-identity-reads-in-the-order-irix-makes-them), [the diagnostic's raster tests](ide-raster-tests.md#what-the-tests-do-not-settle) and [the GL client](../../software/opengl/gl-command-details.md#grades-and-sources) |
| pixel formats and arithmetic | Unknown: the rounding, clamp and width of Z, alpha, blend, logic-op, fog, texture and dither arithmetic, and the pixel-ownership rule at shared edges; would be settled by the diagnostic's expected checksums replayed against a model or readbacks on a board ([raster arithmetic table](raster-reference.md#table), [packed colour](packed-colour.md#the-visual-word-by-word), [visual buffers](visual-buffers.md#building-blocks)) |
| algorithms | Unknown: how an antialiasing weight is quantised, the weight direction for points and the line end-fade shapes; would be settled by the diagnostic's expected values for points and lines or readbacks at known sub-pixel offsets ([antialiased points and lines](antialiasing.md#lines), [the two-engine row split](two-re.md#which-engine-draws-which-rows)) |
| errata and driver workarounds | [Contradictions found in the published documents](board-facts.md#contradictions-found) and [board facts, open conflicts](visual-buffers.md#limits-and-open-conflicts) |
| board wiring | [Octane and Origin attachment](board-identity.md#octane-and-origin-attachment), [Origin XIO slot](origin-xio-slot.md#what-the-manuals-say) and [the second GIO slot](indigo2-second-board.md#naming-three-numberings-for-one-slot) |

Checklist: complete
