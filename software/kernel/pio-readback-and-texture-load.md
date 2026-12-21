# MGRAS programmed-I/O pixel read-back, texture load, and state under one resident context

What shipped software does to read pixels back by programmed I/O, to load texture memory without the DMA path, and what it does about GL state when only one context image is resident on the board. It answers, for a Windows NT driver, whether those paths exist at all, in what order the diagnostic drives them, and what is still open. The DMA forms, the inline write forms and the list of what the board decodes with no host-interface program are in [hq4-image-write.md](hq4-image-write.md); the context image and the context switch are in [hq4-host-interface.md](hq4-host-interface.md) and [gl-commands.md](../opengl/gl-commands.md). Earlier settled facts are cited by gr4 commit: `45d27ad` (program start, no-program grading), `ecd1edf` (control commands, burst and DMA with no program, the take-back), `a33c43a` (boot calls).

## Sources and grades

- The 6.5.7 diagnostic's programmed-I/O raster-engine transfer routines (frame buffer and texture memory, write and read), its video-timing test's frame-buffer read, and the register-name header; read in our own words, no file names.
- X server `impactpc.so` 6.5.0 and the kernel `mgras.a` objects, only to establish absence: no shipped routine uses the programmed-I/O read or write for pixels or texture.
- [icd-sequences.md](../opengl/icd-sequences.md) for the one-resident-image analysis.

Grades: **software expectation** is what a source or an object does, and what the writer therefore assumes of the board; **inferred** and **unknown** as in [AGENTS.md](../../AGENTS.md#7-published-documents). **Established** and **observed** are as in [AGENTS.md](../../AGENTS.md), and so is **approximation**. Nothing here is from a board; every transfer below runs in the diagnostic **after** the host-interface program is loaded (gr4 `ecd1edf`).

## Answer

| Question | Answer | Grade |
|---|---|---|
| Does a programmed-I/O read-back of the frame buffer exist? | Yes, in the diagnostic: block type 2 with the programmed-I/O start bit, then reads of CHAR_H (through the execute alias, +0x1000) and CHAR_L in turn | software expectation for the diagnostic; software expectation that it works with no program |
| Does a programmed-I/O texture load exist? | Yes, in the diagnostic: the same set-up with the transfer device field set to texture memory and block type 3, data as CHAR_H stage and CHAR_L execute pairs | software expectation for the diagnostic |
| Does any shipped IRIX software use either? | No. The X server and libGLcore read and write pixels by DMA (`mgrasReadFBBlock`, `mgrasWriteFBSubBlock`, the kernel's texture save and restore); no store of the programmed-I/O start bit appears in them | software expectation as absence in the routines read |
| Does the board take state tokens under one resident context image after a replay? | The shipped case is: the kernel makes a default context resident before any client word and the X server then sends its 2D register writes under it. GL tokens only ever follow a switch to a GL context image. Whether tokens run under the default image alone is not shown | unknown |

## Programmed-I/O write and read, in the diagnostic's order

The values are for the frame buffer (pixel processor device) unless the texture case is named. Every register write is the numeric packet of [text-and-8bit-modes.md](../xsgi/text-and-8bit-modes.md#packet-forms-the-x-server-writes) or a control command.

1. Wait for command-FIFO room (the diagnostic's `WAIT_FOR_CFIFO`).
2. XFRMASKLOW and XFRMASKHIGH all ones, FILLMODE with the block type (3 for write, 2 for read). The diagnostic skips these for a texture write.
3. XFRSIZE and XFRCOUNTERS = `rows << 16 | columns`, XFRMODE (component type and pixel format: RGBA with 1-byte components, RGB with 2-byte components for the 12-bit case, RGBA4 with 2-byte components for texture memory).
4. Raster-engine-interface scan width (control command 0xa02) = bytes per row; DMA type (0xa06) = 4 for a write and 2 for a read.
5. Frame buffer: BLOCK_XYSTARTI = `x << 16 | y`, BLOCK_XYENDI = last column and row (inclusive). Texture read: start (0, 0) and end `(cols - 1, rows - 1)`; texture write: no corners.
6. Frame buffer only: PixCmd = 3 (write) or 2 (read), PP1FILLMODE (pixel type RGBA8888 or RGB 12-12-12, buffer count 0, buffer size 1, logic op 3 = source, draw buffer 1), DRB pointers, DRB size, colour masks. The DRB size is computed from the screen width X: `Xtiles36 = ceil(X / 192)` (7 for 1344, 11 for 2112), `Xtiles9 = ceil(X / 768)`, `DMA line count mask = 4 - number of RE4s`, `DRB_RSS = number of RE4s - 1`. **Software expectation** for the diagnostic's arithmetic; field positions are in the pixel-processor header.
7. XYWIN = 0 (not for a texture write).
8. Before the kick the set-up polls the raster engine's STATUS (0x15e) for idle (up to 500 reads) and only warns if it never idles on a write; on a read a busy engine is an error message.
9. Kick: for a read, XFRCONTROL with the direction and device but no start bit (the diagnostic's "warn the engine of the direction" write); then the alias execute of the block opcode (IR_ALIAS execute, set-up bit and opcode 8); then XFRCONTROL with the programmed-I/O start bit (bit 1; the burst form uses the DMA start bit instead).
10. Data. Write: pairs of CHAR_H (stage) and CHAR_L (execute), each one 32-bit word, high word first, with a command-FIFO room check every so many pairs. Read: first poll STATUS bit 8 (command FIFO empty) up to 0xffff times, a timeout being an error; then per pair load CHAR_H through the alias at +0x1000 of its direct-window address and CHAR_L at its own address. In a 36-bit RGB frame buffer a word pair carries four components as 16-bit halves (red and green in the CHAR_H word, blue and alpha in the CHAR_L word), 12 bits of data each.
11. Finish: PixCmd = 0 after a read; then wait as for the programmed-I/O mode in [hq4-image-write.md](hq4-image-write.md#host-to-board-image-write-the-sequence): poll the busy word until the host-interface-sync, host-interface, command-FIFO, CD and raster-interface bits are clear, then HQ status bit 1. No CD-flag command is sent in this mode.

**Word counts.** For RGBA 32-bit pixels, one word per pixel. For 12-bit RGB it is 1.5 words per pixel (`3 * pixels / 2`). For texture memory with one texture RAM and 4/4/4/4 texels, one word per two texels; with luminance and double buffering on one texture RAM, one word per four. With four texture RAMs the word count of a write is one word per two texels and of a reverse read twice the pixel count. **Software expectation** for the diagnostic's arithmetic.

**Component format on read.** The diagnostic's own comment on its frame-buffer read says the 12-bit colour held in CHAR_H and CHAR_L has its least significant bit at bit 4 and its most significant at bit 15, "msbs replicated in bits 3-0": each 16-bit half is `(c12 << 4) | (c12 >> 8)`. **Software expectation** as the comment; the board's output was not measured. This is the read format; the write format for 12-bit components was not stated in words and the 8-bit forms are in [text-and-8bit-modes.md](../xsgi/text-and-8bit-modes.md).

## Texture memory

- The diagnostic loads one or four texture RAMs this way for its texture DMA test; the loader's transfer device field is XFRCONTROL bit 2, `1` for texture memory ([hq4-image-write.md](hq4-image-write.md#programmed-io-texture-load-and-read-back) for the formats). The kernel's own texture save and restore uses the DMA path with the TL_* registers ([gl-commands.md](../opengl/gl-commands.md)), not this one.
- Which of the two paths leaves the texture state the GL driver expects (the TL address and the mipmap registers) is not shown. The diagnostic uses `TL_*` loads only through DMA.
- **No shipped code runs a programmed-I/O texture load.** A driver that wants one with no DMA has only the diagnostic's order as its source.

## State under one resident context

What is known about GL state tokens when there is exactly one context image on the board ([icd-sequences.md](../opengl/icd-sequences.md) has the detail, summarised):

- `MgrasStart` allocates the default context image and switches to it before any client word; so every word a client or the X server ever sends follows a switch that loaded an image. **Software expectation** (gr4 `ecd1edf` and earlier).
- The client never writes a context image and does not resend state on a make-current; the kernel's per-context image is the only state carrier across a switch. **Software expectation.**
- The 2D numeric path (every sequence in [text-and-8bit-modes.md](../xsgi/text-and-8bit-modes.md)) runs under the default image only. So 2D work under one resident image is the shipped X server's own configuration. **Software expectation.**
- Nothing shipped sends GL tokens with no image loaded, or replays a state stream twice under one image. The host-interface program's context handler (`hq3ctxsw`, `hq3modes`) would answer it and is not decoded. **Unknown.**

A driver can therefore build its first hardware GL on the default image only if it accepts the risk that the program's handlers expect state placed by a switch (the clip words of the image, the window origin); a safer first step is to load a context image once through `MgrasCtxsw`'s exact sequence (63 words, handshake on bits 19 and 28) and never switch again.

## Implementer checklist

1. For 2D and console work use the numeric packet paths, not programmed-I/O pixel transfers.
2. If a programmed-I/O read of the frame buffer is needed (a screen capture), use the order above with 12-bit RGB (36-bit PP1 format), poll STATUS bit 8 before the first read, read CHAR_H through `+0x1000` and CHAR_L plain, and expect 12 bits at bit 4 with the high bits copied into bits 3:0.
3. Do not use the programmed-I/O texture load until a board or model run shows it works with your program loaded.
4. For one resident GL context, copy the kernel's context-image build and its switch handshake rather than sending tokens with no image.

## Still unknown, and what would settle it

| Unknown | What would settle it |
|---|---|
| Whether the programmed-I/O read and write work with no host-interface program | A run with the stall bit set and nothing loaded (gr4 `ecd1edf` has the same question for burst and DMA) |
| What the 12-bit write format is (the read comment gives the read side) | A write-then-read of known words |
| Whether tokens run under the default image alone | The host-interface program's context handler decoded; or a model run that loads the default image once and sends a state stream twice |
| Whether the board's DRB size encodes more than the tile counts the diagnostic computes (fields of the register) | The pixel-processor description |
| The exact waits of the diagnostic's finish step | Reading its wait routine (the busy and status bits come from [hq4-image-write.md](hq4-image-write.md), not re-read for this page) |
