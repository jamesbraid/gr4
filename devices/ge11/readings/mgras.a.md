# Readings: the kernel routines that send GE11 tokens (`mgras.a`)

One entry per distinct build of each routine in IRIX 6.5.22 and 6.5.30; byte-identical copies share it.
The command port is at board offset `0x120400` in the IP27 and IP30 objects and `0x070080` in the IP28
ones, and a 64-bit store there is a header word followed by a payload word. Token numbers and handlers are in
[geometry-tokens.md](../geometry-tokens.md#kernel-tokens-and-the-geometry-engine-addresses-they-reach). Descriptor
words of class `0x0008` program the host DMA engine
([header classes](../../../software/opengl/gl-commands.md#header-classes)).

## ERAM transfers

Both directions loop over the engine count (board information byte `+0x2b`). After each loop the routine adds
`words * engines` to one of two 64-bit totals in the board record, chosen by whether the ERAM address is below
`0x10000` minus a word of the record. The two routines take their arguments in different orders: the read takes
the ERAM address, the host address, then the word count; the write takes the host address, the ERAM address,
then the count.

- `MgrasEramRead` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras.o)` at 0xf18
  **Established.** Queues an engine-to-host DMA for each engine: descriptor registers `0x00`, `0x04` (pitch `0x20000`), `0x05`, `0x06`, `0x07` (one row), `0x08` (bytes) and the kick byte `0xbd` to `0x0b` (stores 0x1030 to 0x105c). It then sends token `0xfc` with the ERAM address and a count word tagged `0x100`, in pieces of at most 16382 words with token `0xf9` between pieces. When bit 2 of the host address is set the pass starts one word lower and reads one word more (test at 0x1064). No FIFO level is polled and the routine returns 0.

- `MgrasEramRead` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras.o)` at 0xf18
  **Established.** The Origin copy makes the same stores to `0x120400` as the Octane one; it differs in the board-record offsets it uses, which are 40 bytes higher: the DMA-table arguments at `+0x6d0` and `+0x6e0`, the word it clears at `+0x6ec` and the totals at `+0x710` and `+0x720`. It calls `MgrasInstallTxTbl_Kern` at 0xf5c with slot 2 first.

- `MgrasEramRead` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras.o)` at 0xfc8
  **Established.** The Indigo2 build sends the same descriptor words and token `0xfc` through `0x070080`, but before each `0xfc` it reads the word at board offset `0x070004` and waits while bits 6:0 exceed bits 28:22 less 5 (0x1158 to 0x11a8), calling `us_delay(1)` up to 1000 times. On expiry it prints a message and returns -1; otherwise it returns 0.

- `MgrasEramWrite` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras.o)` at 0x11f0
  **Established.** Writes host memory into ERAM. It first stores `0x00000e00` to the pixel-format bank (header `0x000c0004`, store at 0x1244). For each engine it splits the count into chunks of at most 900 words: a host-to-engine descriptor, token `0xfd` with the chunk length, the kick byte `0xa5`, then token `0xfb` with the ERAM address and the length (stores 0x12d8 to 0x133c). Token `0xfa` closes each engine's set (0x1344). It returns 0.

- `MgrasEramWrite` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras.o)` at 0x11f0
  **Established.** On Origin the chunked write is the Octane sequence with the record offsets moved up by 40 bytes (`+0x6ec` cleared, totals at `+0x710` and `+0x720`); the call that installs the DMA translation table is at 0x122c and the chunk limit of 900 is loaded at 0x12bc.

- `MgrasEramWrite` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras.o)` at 0x132c
  **Established.** Indigo2 form of the chunked write, through `0x070080` with the length store at `0x070084`. Ahead of each chunk it waits while the level in bits 6:0 of `0x070004` exceeds bits 28:22 less 20 (0x14ec to 0x153c), polling with `us_delay(1)` for at most 1000 tries, and returns -1 with a message if it never drains.

## Board start

- `MgrasStart` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras.o)` at 0x2058
  **Established.** Brings the loaded programs into service. It sends token `0xff` with the engine count and token `0x8c` with the raster-engine count halved (stores 0x214c and 0x2178), then writes the host-interface configuration word to `0x011000` (`0x108c`, or a value from a kernel option, with the engine count ORed in, bit 3 cleared and `0x40000` added). It builds the semaphores, context table and ERAM resource map, loads the first context with `MgrasCtxsw` (0x22b4), initialises the raster backend (0x23d4) and the global texture manager (0x2410), stores one `0x000a0704` word (two, around `0x0000f200`, with more than one engine) and enables retrace interrupts (0x2440). It returns 0 or -1.

- `MgrasStart` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras.o)` at 0x2214
  **Established.** The Origin start routine sends the same `0xff` and `0x8c` words (0x22d8, 0x2300) and writes the configuration word at 0x237c. Around them it uses the flow-control calls of the Origin kernel, and it installs `mgras_hq4_hiwater_intr` as the high-water handler (0x2854). The context load is at 0x2438, the backend initialiser at 0x2558 and the retrace enable at 0x25c4.

- `MgrasStart` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras.o)` at 0x20d0
  **Established.** For Indigo2 the two count words go to `0x070080` (stores 0x2134 and 0x2170) and the configuration word, default `0x7e8c`, goes to `0x050000` (0x21c4) with no `0x40000` bit added. It then stores `0x10000` to `0x070008`, runs `MgrasCtxsw` at 0x22d0, `MgrasInitRasterBackend` at 0x2400, `MgrasInitGblTexMgr` at 0x2444 and `MgrasEnableRetraceInterrupts` at 0x2478.

## Window state

- `MgrasValidateClip` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras.o)` at 0x3364
  **Established.** Rebuilds a context's window packet when the window's two change stamps differ from the stored ones: up to four clip rectangles from the window record, each packed as x and flipped-y ranges with a bit per rectangle in a mask, plus draw-buffer pointers from `compute_drb_pointers` (0x3470 and 0x3484). The 15 words go into the context image at `+0x40` to `+0x74` and bit 29 of its flags word is set. When the context is the one loaded, they are also sent as header `0x0000e43c` in eight 64-bit stores (0x36a4 to 0x3708), then `0x100000` goes to the flag-set word at `0x020010`.

- `MgrasValidateClip` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras.o)` at 0x37b8
  **Established.** Origin copy of the clip rebuild: same `0xe43c` packet, stored from 0x3afc to 0x3b60, after `RRM_CheckValidFault` (0x3a94); if the draw-bank object has changed it ends in `MgrasValidateBanks` (0x3a50). A negative result from either call gives -1.

- `MgrasValidateClip` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras.o)` at 0x3204
  **Established.** Before sending the `0xe43c` packet through `0x070080` (stores 0x3588 to 0x35f8) the Indigo2 routine waits for FIFO room with `MgrasFlushHQ3` (0x353c), passing bits 28:22 of `0x070004` less 16, and returns -1 if that fails. The flag-set word it writes `0x100000` to is `0x070008`.

## Context switch

The image of a context holds four saved registers, a 63-word command stream and a flags word.

- `MgrasCtxsw` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras.o)` at 0x7a5c
  **Established.** Swaps the outgoing context for the incoming one. It takes two semaphores with a 100-tick timeout armed (0x7ae8), saves the registers at `0x011000`, `0x011008`, `0x011030`, `0x011040` and `0x011050` into the outgoing image, and starts the save program by writing `0x4fc` to `0x130500` (0x7bdc). After the save-done semaphore it writes 63 words of the incoming image (from `+0x38`) to `0x120400` (0x7c80 to 0x7cbc), waits again, restores the registers and, when the incoming context is the kernel's own, sends token `0xf4` (0x7f38). It returns 0, or -1 on a timed-out save.

- `MgrasCtxsw` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras.o)` at 0x7e50
  **Established.** The Origin switch keeps the Octane order: the registers at `0x011000` onwards are saved, `0x4fc` starts the save (0x8058), the 63 words follow to `0x120400` (stores 0x811c and 0x8138) and token `0xf4` is sent at 0x82bc. It differs in having no flow-control attach calls, and it waits for FIFO room with `MgrasFlushHQ3` at 0x7fd0.

- `MgrasCtxsw` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras.o)` at 0x70d0
  **Established.** Indigo2 switch: the register block is at `0x050000` (saved words from `0x050000`, `0x050114`, `0x050018` and `0x050010`), the save program is started by `0x4fc` to `0x050050` (0x72ac), and the incoming stream goes to `0x070084` one word at a time (0x7428) with a FIFO level poll on `0x070004`. Token `0xf4` follows at 0x75ac for the kernel's context.

## Swap, texture base and queries

- `MgrasSchedSwapBuf` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_retrace.o)` at 0x1030
  **Established.** Queues a buffer swap. After the swap-task check accepts it (0x1078) and `MgrasValidateBanks` runs, it takes the swap semaphore, arms a 15-tick timeout (0x1188), records the bank and interval in the board record, stores `1024` to `0x011040` and sends token `0x37` with no payload to `0x120400`, which waits for the pipeline in the engine's `sync` routine. It returns the check's result, or 0.

- `MgrasSchedSwapBuf` in `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_retrace.o)` at 0x1030
  **Established.** Same swap request on Origin, with the record fields at `+0x780` to `+0x794` in place of `+0x758` to `+0x76c`; the lock at `+0x970` is taken at 0x1064 and the `0x37` header `0x00003700` is stored after the timeout call at 0x1188.

- `MgrasSchedSwapBuf` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_retrace.o)` at 0x11dc
  **Established.** Indigo2 form of the swap request: the interval register is `0x050018`, the `0x37` header goes to `0x070084` (0x13a4), and `0x401` (1025) is first written to `0x05000c` when bits of `0x070008` are clear (0x12c8 to 0x12dc). The semaphore wait falls back to `delay(1)` polling.

- `_MgrasWriteTexBase` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex.o)` at 0x0
  **Established.** Sends token `0xeb` with one payload word, the context's texture base block: a single 64-bit store at 0x24 to `0x120400`, header `0x0000eb04` (the object builds it from `0x3ac1` shifted left by two) above the second argument. The same ten instructions are in the IP27 object.

- `__Mgr_ReturnMode` in `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex_io.o)` at 0x10bc
  **Established.** The kernel's blocking query. It clears bit 17 by writing `0x20000` to `0x020018`, sends header `0x0000a20c` and its first three arguments to `0x120400` (0x10e8 to 0x10f8), polls `0x020010` with `us_delay(1)` until bit 17 sets, and returns the word at `0x028004`. It has no timeout.

- `__Mgr_ReturnMode` in `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_tex_io.o)` at 0x1144
  **Established.** The Indigo2 query uses the older offsets: clear word `0x07000c`, port `0x070080` (stores 0x116c to 0x1178), ready bit 17 of `0x070008` and answer at `0x070014`, with the same `0x0000a20c` header and the same unbounded `us_delay(1)` poll.

## The objects read

| Object | What the token senders in it are |
|---|---|
| `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras.o)` | **Established.** Octane member holding `MgrasStart` (0x2058), the two ERAM transfer routines (0xf18, 0x11f0), the window packet (0x3364) and the context switch (0x7a5c) |
| `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras.o)` | **Established.** Origin member with the same five senders at their own offsets, the switch at 0x7e50 and the window packet at 0x37b8 |
| `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras.o)` | **Established.** Indigo2 member, the one that polls the FIFO level at board offset 0x70004 before ERAM commands (0x1158, 0x14ec) |
| `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_retrace.o)` | **Established.** Octane retrace member; its swap request at 0x1030 is the one sender of token `0x37` |
| `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_retrace.o)` | **Established.** Origin retrace member, the `0x37` swap request with a record layout 40 bytes further on |
| `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_retrace.o)` | **Established.** Indigo2 retrace member; its swap request at 0x11dc writes the interval to `0x050018` |
| `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex_io.o)` | **Established.** Octane texture I/O member holding the blocking query (0x10bc), which reads its answer at 0x28004 |
| `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_tex_io.o)` | **Established.** Indigo2 texture I/O member; the query at 0x1144 reads its answer at 0x70014 |
| `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_tex.o)` | **Established.** Octane texture member holding the `0xeb` texture-base sender at 0x0, ten instructions long |
