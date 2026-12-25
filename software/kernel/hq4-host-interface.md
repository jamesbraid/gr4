# MGRAS HQ4 host interface

How the host interface chip on an IMPACT board works as the IRIX software
drives it: the interrupt block, the context-switch handshake, the buffer swap
command, the status waits the kernel and client make, the FIFO thresholds, the
Octane page-list layout and the identity and serial reads. The register and
word facts are in [devices/mgras/registers.toml](../../devices/mgras/registers.toml). This page gives the
sequences and says what is still open. The command word framing is in
[gl-commands.md](../opengl/gl-commands.md). The two raster engine boards are
in [two-re.md](../../devices/mgras/two-re.md).

## Sources and grades

- The IRIX 6.5.30 IP27 kernel `unix.IP27` (SHA-256
  `567474674eaa83d3...`, the copy in the 6.5.30 tree; a kernel with SHA-256 `cbdb02ea5d334ecac949a6524a363e6c945f94baf438d41e8d9248eda0377bdf` (12,111,512 bytes) that is not held, and the routines
  were re-read in this one), read as disassembly with names from its symbol
  table. Routine names below come from that table. Re-read here: the interrupt
  dispatch bit masks, the 63-word loop and `0x4fc` write of the context switch,
  and the `0xc8000000`/`0xe8000000` timing writes. The remaining sequences on this
  page were not re-derived.
- The IRIX 6.5.30 kernel `/unix` with SHA-256 `99040083dd5e6073d2b4a951ac72be130a1dd3dc624d9c9e6477f9b181c96c3f` (11,101,168 bytes) is not held; the retrace attach path was read in the
  `unix.IP27` above.
- The graphics members of the IRIX 6.5.30 IP30 `mgras.a` archive (SHA-256
  `32a535dc595727594b6ddf50897d87fced83202f5f78d271d22d97ab330f4614`) and the IP30 `heart.o`
  (`do_heart_intr_alloc`, `0x1028`), read as disassembly for the interrupt-destination section.
- The graphics members of the IRIX 6.5.30 IP27 `mgras.a` archive (SHA-256
  `c3b1faac9a98280b117cd9f054c4c737d1f9844d697b8ed17bfd7e70b8e7134f`), read as
  disassembly.
- The Octane IDE graphics diagnostic `ide.IP30` (SHA-256
  `19d7a194cb417330475df9a187379404d413c72433cfc97fc9e238f0fe170d69`), read as
  disassembly. Its register tests and start-up writes are software expectations.
- The stock Octane PROM, read for the serial-number record routine. Not re-read:
  the PROM image is not in this checkout.
- The Linux IMPACTSR framebuffer driver for Octane, carried in Joshua Kinard's
  2008 IP30 patch posts to the linux-mips list (a forward port of Stanislaw
  Skowronek's Octane work; the mail archive here exposes only the start of the
  attachment, so the driver text was not re-read), and Peter Fürst's 2011 Indigo2
  adaptation. That driver was reverse-engineered against IRIX's X server, so it is
  not an independent source.
- The public X.Org Impact driver, read for its wait on bit 0 after a DMA.

Grades follow the legend in [AGENTS.md](../../AGENTS.md#7-published-documents),
applied as follows. **Established** here means a shipped binary's code reads or
writes the value, or a published document states it. That is a fact about what
the software does. **Inferred** covers a software expectation about the board and
any hardware behaviour read from one. **Unknown** means nothing held settles it.
Nothing on this page is a register manual, a bus measurement or a result from a
running board.

## Interrupt block

The kernel's use of the interrupt block, in address order.

| Offset | Defs name | Kernel use | Grade |
| --- | --- | --- | --- |
| `0x011008` | `HQ_CTX_WORD_OFFSET` | per-context word, saved by the switch and written from the incoming context after the first handshake | established; meaning unknown |
| `0x011020` | `HQ_INTR_STATUS_OFFSET` | status word; the general handler reads it masked by the enable word | established |
| `0x011028` | `HQ_INTR_PENDING_CLEAR_OFFSET` | write-one-to-clear for the status word | inferred |
| `0x011030` | `HQ_CTX_ENAB_OFFSET` | per-context word, saved and restored by the switch | established; meaning unknown |
| `0x011038` | `HQ_CTX_ENAB_CLEAR_OFFSET` | written all ones by the switch tail | established; meaning unknown |
| `0x011040` | `HQ_INTR_ENAB_SET_OFFSET` | interrupt enable word, readable | established; set behaviour inferred |
| `0x011048` | `HQ_INTR_ENAB_CLEAR_OFFSET` | write-one-to-clear for the enable word | inferred |
| `0x011050` | `HQ_INTR_LEVEL2_ENAB_OFFSET` | second-level enable; bit 4 is the FIFO low-water source | established; bit 3 and bits `0x1e8` unknown |
| `0x011058` | `HQ_INTR_LEVEL2_CLEAR_OFFSET` | second-level clear | inferred |
| `0x011060` | `HQ_INTR_DEST_UPPER_OFFSET` | interrupt destination, upper word: target widget bits 27:24, bit 29 set, address bits 47:32 | established (value written); role inferred |
| `0x011068` | `HQ_INTR_DEST_LOWER_OFFSET` | interrupt destination, lower word: address bits 31:0 | established (value written); role inferred |
| `0x011070` | `HQ_INTR_VECTOR_OFFSET` | packs three vectors: low-water in bits 7:0, general in 15:8, retrace in 23:16 | established |
| `0x011098` | `HQ_SERIAL_MASTER_OFFSET` | one-wire master for the serial-number record | established |

The kernel's `0x011000` control word is `HQ_GE_SELECT_ADDR` in the defs file.
Its bit meanings are still unknown.

The start-up writes `0x3008a200` to the enable word after it sets the enable
clear word to all ones. The kernel's sites fit a set-and-clear pair, so the
enable word takes the bits written and leaves the rest. The set behaviour is
inferred from the pairing, not from a board.

## Interrupt sources

`MgrasGeneralInterrupt` reads the status word masked by the enable word and
serves one source per call, in the order below. Each entry is established from
the kernel's dispatch code, except the enable of source 16, which is in the DMA
fence routine.

| Bit | Value | Handler action |
| --- | --- | --- |
| 16 | `0x10000` | releases a board semaphore and acknowledges the bit; the IP30 6.5.30 kernel also enables it at `0x011040` and sleeps on it for a large DMA write (established as code; [DMA write fence](../../devices/hq3/README.md#dma-write-fence-flag-16)) |
| 28 | `0x10000000` | releases the second context-switch semaphore |
| 10 | `0x400` | clears its enable, acknowledges with `0x401` and runs the swap finish |
| 29 | `0x20000000` | reports a flow-control or command-FIFO overflow |
| 9 | `0x200` | reports an HQ program error |
| 13 | `0x2000` | reports a DMA address-range error |
| 14 | `0x4000` | reports a command-FIFO privilege violation |
| 15 | `0x8000` | reports a DMA access or stack overflow and marks the board failed |
| 19 | `0x80000` | releases the first context-switch semaphore |

The default enable names bits 9, 13, 15, 19, 28 and 29. Bit 10 is enabled only
around a swap. Each error source is cleared in the enable word when the handler
serves it, so it stays off until the next switch restores the enable word
(established). The handler returns after each source, so the interrupt line must
stay asserted while an enabled source is still pending. That is inferred. The
alternative, one pulse per event, would lose the second of two simultaneous
sources.

### Reading the source bits without their enables

The general handler sees a bit only through the enable word, so the handler's own reads say nothing about an unenabled bit. Two other readers do. The swap scheduler tests `0x020010 & 0x401` (the flags word, [gl-commands.md](../opengl/gl-commands.md#port-and-status-offsets)) before it sets the bit 10 enable, and clears a hit through `0x011028`; the client polls the same word for bit 16 (sync complete), 17 (query ready) and 20 (flush), none of which is in the default enable. So **established** that bit 10 and bits 16, 17 and 20 show in the flags word with their enables clear; that the flags word and the interrupt status word are the same latches seen through and without the mask is inferred from the clear write. For bits 19 and 28, the context-switch handshake, no shipped code reads them except through the enable mask (the switch sleeps on the interrupt), so whether a poll of `0x020010` would see them is **unknown**. The 6.5.7 library names the HQ4 enables separately: `flag_intr_enab_*` for the flag sources and `stat_intr_enab_*` for the status source (the low-water interrupt), which fits the two enable words above. **Settled by:** a read of `0x020010` across a context switch with the interrupt enables clear, on a board or model.
The general handler tests only bits 9, 10, 13 to 16, 19, 28 and 29, and the low-water and retrace interrupts have their own vectors. Whether
`0x011020` shows either of those two sources, and at which bit, is **unknown**: no shipped code reads it for them.

## Retrace interrupt

- `mgras_attach` connects four crosstalk interrupts in this order: the general
  handler, the low-water handler, the retrace handler and the HQ4 error handler.
  It packs the first three vectors into `0x011070` as above. Established.
- The retrace enable is VC3 register `0x1e`, written through `0x072038`. The
  kernel reads the display-bus room in `0x020100` bits 4:0 first, sets bit 0 of
  its copy and writes it back. Established as the kernel's enable.
- That bit gates the board's retrace message is inferred. The reasoning is the
  sibling Newport video controller, whose interrupt enable sits in the same bit
  position in its own control register. The analogy is between two chips.
- The kernel never sets bit 0 of `0x011040` and writes no acknowledge to the
  board for a retrace. Its retrace handler reads status, reprograms the XMAP
  buffer selection and wakes waiters. The only latch it clears is the Hub's
  pending bit. Established from the handler's code.
- The handler reads and writes no board word at `0x020028`, `0x020038` or `0x020044`. The accesses at those displacements in
  `MgrasRetraceHandler` (6.5.30 `unix.IP27` at `0xc00000000038e11c`: `0x38e54c`, `0x38e558`, `0x38e560`, `0x38e598`, `0x38e5c8`
  to `0x38e600`) use a record pointer: a halfword at +0x28, a doubleword at +0x38 and a word at +0x44 of the 40-byte
  per-window swap records the handler walks. Its board accesses are the status word `0x020000` (bit 19, up to ten polls a
  microsecond apart), the room word `0x020100` and the XMAP stores at `0x071c88`, `0x071d80`, `0x071e00` and `0x071e80`.
  Established as the code. No source held names a board register at those three offsets.
- Inferred: the board sends one interrupt per retrace while the VC3 bit is set.
- The kernel's graphics fault path sleeps on a resource's retrace wait queue
  until the retrace handler validates it. Established.

## Where the board's interrupt packets go

Question: when the board raises an interrupt towards HEART on an Octane, does the path use only the destination widget, or the target address as well?

**Answer (inferred): both are programmed and both are in the packet. The kernel gives the board the same two values it gives every widget. HEART is addressed by widget number, and it recognises an interrupt by the address of the write, so a packet to another offset is not an interrupt.** Nothing read shows the board ignoring the address. Whether HEART checks the address is the open half: **Unknown: would be settled by a HEART specification or a capture of a write to another offset of its widget space**.

- **What the kernel writes** (**established**, the 6.5.30 IP30 `mgras.a`, `mgras_init.o`: `mgras_attach` at `0x47c` and `MgrasSetHQ4IntrVectors` at `0x7a8`, read in full). `mgras_attach` allocates four crosstalk interrupts and then connects them. The first takes whatever CPU the allocator picks and the other three ask for that CPU through the device description. In allocation order the first is the general handler, the second the FIFO low-water handler, the third (error-interrupt flag set, so HEART gives it a widget error vector) the HQ4 error handler, and the fourth (graphics priority) the retrace handler; the driver keeps them in the order general, low-water, retrace, error. The 6.5.30 IP30 `heart.o` `do_heart_intr_alloc` stores target 8 and address `0x80` in every handle. `MgrasSetHQ4IntrVectors` takes the target widget and the address from the first handle only and builds, once per board, the words below. For HEART the widget is HEART's own widget number (crossbar port 8, `HEART_ID` in the Octane board header) and the address is the widget-space offset `0x80` (`HEART_XTALK_ISR` in the IRIX 6.5.7 HEART header; the same header's destination-word macro packs the vector at bits 31:24 and the target widget at 19:16 of the upper word, with address bits 47:32 below).
  - `0x011070`: three vectors, as above.
  - `0x011060`: target widget in bits 27:24, bit 29 set, address bits 47:32 in 15:0.
  - `0x011068`: address bits 31:0.
  - Two 32-bit stores at window offsets `0x30` and `0x38`: the upper word (vector of the error-flagged handle, the HQ4 error handler, in bits 31:24; target widget in 19:16; bit 20 set; address bits 47:32) and the address bits 31:0. The generic Crosstalk widget layout puts its interrupt destination words at `0x34` and `0x3c`, so these sit four bytes below. The generic registers hold their 32 bits in the low half of the doubleword at `0x30` and `0x38`, which a big-endian processor reaches at `+4` (the Bridge specification lists them at the doubleword addresses `0x30` and `0x38`), so a 32-bit store at `0x30` lands in the other half; the window pointer is the plain widget base (`xtalk_piotrans_addr` at offset 0), so whether the board's registers differ from the generic layout was not read (**unknown**).
- **What the crossbar and HEART do** (**Established** for the cited specification sections; the OpenBSD and Linux use is **Secondary**). The Octane crossbar routes by the packet's target id (Crossbow ASIC specification rev 12.0, section 4.3.6), here HEART. HEART takes interrupts as writes to its widget register at offset `0x80`: IRIX writes that offset into every widget, OpenBSD and Linux use the same, and the data carries the vector in bits 7:0 and set-or-clear in bit 8 (Crossbow specification section 3.1.1; Bridge specification pp. 117 to 119). Whether HEART treats a write to a different offset of its widget space as an interrupt is not stated anywhere read: **unknown**.
- **What the error-flagged word enables (established, IRIX 6.5.7 library source).** The library builds the upper window word from the error vector, the target widget, the upper address bits and **one enable: `HQ4_XT_ADDR_ERR_INT_ENAB`**, the crosstalk address-error interrupt. The line that would also enable the response-error interrupt (`HQ4_XT_RESP_ERR_INT_ENAB`) is compiled out under a flag whose name says it does not work, so a board programmed this way raises the error vector for an address error and not for a response error. The board's own word pair carries four vector fields in the vector register (named video, vertical, flags and status: the status field is the low-water interrupt, the flags field the general one, the vertical field the retrace; the video field and an expansion interrupt are marked not yet used), and the control word's upper half enables only the vertical interrupt (`HQ4_VERT_INTR_ENAB`), with the video and expansion enables written as zero. The retrace handler is attached as a thread at priority 250; the source comment says it must run on a thread for audio to work.
- **Does the error-flagged window word ever deliver? Yes for an address error (established by the enable above); never observed.** The kernel programs the window pair (`0x30`
  and `0x38`) with the destination of the handle that carries the error flag, the HQ4 error handler, and the board's own pair
  (`0x011060`, `0x011068`) with the first handle's destination for the three board vectors. A pair programmed for exactly
  one interrupt, whose handler the kernel installs, would be pointless unless the board or the widget core sends the error
  interrupt to it, so a model that raises the error vector should send the write the window pair describes (vector in bits
  31:24 of the first word, target widget in 19:16, bit 20, address bits 47:32, and the second word's address bits 31:0, as
  above). What conditions raise it: an address error is the one the library enables; how the board decodes the two words and what
  address error means (**unknown**, since no HQ4 specification is held and no software reads either pair back; **settled by** the HQ4 chip documentation, or a model that
  issues a crosstalk access to an unmapped offset and watches the pair deliver).
- **Why this is inferred, not established.** No HQ4 specification is held, so that the board sends the programmed address rather than a fixed one is a reading of the packing, with the generic widget behaviour as support. The two copies (board words and window words) are consistent with the board using its own pair for the three board vectors and the window pair for the error vector, which fits the vector packing, but no software reads either back.

**The same words on an Origin or Onyx2 host (IP27).** The IP27 `MgrasSetHQ4IntrVectors` (6.5.30 `IP27boot/mgras.a`, `mgras_init.o` `0x8d8`) is said to match the IP30 routine instruction for instruction, with different record offsets. The 6.5.7 source of the routine (the graphics library's non-standalone build) names the words: the vector register (`0x011070`), the interrupt control words (`0x011060`, `0x011068`) and the widget destination words (`0x30`, `0x38`). The inputs differ. The target and address come from the first handle's `xtalk_intr_target_get` and `xtalk_intr_addr_get`, and on an Origin the handle is made by the Hub's allocator (`hub_intr_alloc`, in the Origin I/O code).

**The Origin handle's address (established).** The allocator's address is the Hub's pending-interrupt write register, `PI_INT_PEND_MOD` (`0x90`), on the node of the CPU chosen, in crosstalk form (`HUBREG_AS_XTALKADDR`, from the Origin crosstalk address header): `0x8000_0180_0000 + (nasid << 38) + 0x90`. The target is the widget's master Hub widget number, and the vector is the interrupt bit the allocator hands out. For a CPU on node 0 the low 32 bits of the address are `0x01800090`.

**How the board uses it (inferred).** That the board sends its packets to that address, and that the Hub treats the write as "set pending bit = vector", is the generic widget behaviour and not read from the board. The three vectors and the error vector are allocated per handler and differ per boot. **Settled by:** a Hub-side capture of the first retrace write, or the Hub chapter of the SN0 specification for `PI_INT_PEND_MOD`'s data format.

**The IP27 register values (unknown here).** `0x011068` as `0x01800090`, `0x011060` as `0x20008000 | (target & 0xf) << 24` with bits 15:0 `0x8000 | n << 6` for nasid `n`, and the claim that the IP27 routine matches IP30 all rest on `IP27boot/mgras.a`, which is not in the root and was not checked. They stay unknown until it is. The `0x20000000` bit is the one the source ORs in as `HQ4_VERT_INTR_ENAB`; that it is the vertical-retrace enable is **inferred** by elimination.

**Consequence for a model.** Deliver the board's interrupt packets to HEART by the target widget, and have HEART accept them only as a write to widget offset `0x80` with the vector in bits 7:0, bit 8 selecting set or clear. A packet to any other offset should be logged as unexpected, not delivered. Routes tried: the 6.5.30 IP30 and IP27 `mgras.a` attach routines, the IRIX 6.5.7 HEART header and driver, the Crossbow and Bridge specifications, OpenBSD and Linux.

## Context-switch transaction

`MgrasCtxsw(board, incoming, outgoing)` runs on one CPU, under two board
semaphores and a 100-tick watchdog. Expiry is reported as a context-switch
timeout. The steps below are established from the routine's code, in order.

1. Prelude: write `0x80` to `0x011028`. Save `0x011000`, `0x011008`, `0x011040`,
   `0x011030` and `0x011050` with bits `0x1f8` cleared into the outgoing context.
   Clear bits `0x88` of `0x011000` if a board flag allows it, then write the
   word back with the global mask applied and bit `0x1000` set.
2. If the outgoing context is the default context, poll `0x020200` bit 9 until it
   is zero. Write `0xffffffef` to `0x011058` and call the flush routine. The flush
   polls `0x020008` low byte for up to 1 ms. If it does not reach zero, the flush
   sets the low-water level to the wanted level plus one in `0x040008`, sets bit 4
   of `0x011050`, writes the changed bits to `0x011058` and sleeps on the board's
   low-water semaphore. A failure aborts the switch with a message that carries
   the low byte of `0x020008`.
3. Poll `0x008000` until `& 0x1eff` is zero, then write `0x4fc` to `0x130500`.
4. Sleep until the general handler sees status bit 19. The handler acknowledges
   it at `0x011028` and releases the first handshake semaphore. The sleep retries
   every tick while the board is not marked failed.
5. Write the incoming context's word to `0x011008`. Then write exactly 63 32-bit
   words from the incoming image to `0x120400`, with no header, length word or
   trailer. The loop bound is 63 (`0x3f`).
6. Sleep until the handler sees status bit 28. It acknowledges that bit and
   releases the second handshake semaphore.
7. Tail: write all ones to `0x011048`, write `0x1` to `0x040088`, write `0x80` to
   `0x011020`, read bit 5 of `0x011020` into the outgoing context, write `0x70` to
   `0x011028`. Restore `0x011000`, `0x011040`, `0x011050` (with the carried bits),
   `0x011038` (all ones) and `0x011030`. If the incoming context is the default
   context, write `0x0000f400` to `0x120400`.

Consequences, from the same code:

- The transaction closes on the second interrupt, not on a command word. The
  kernel writes nothing after the 63rd image word until the handler has run.
- `MgrasCtxsw` never reads `0x120400`.
- Between the selection and the first acknowledgement, and between the 63rd word
  and the second, this CPU sends nothing to the port. Other CPUs can touch the
  scheduler and status words meanwhile.
- After the tail, the next 4-byte writes to the port are command words from
  whichever process now owns the pipe. The per-context image layout is in
  [gl-commands.md](../opengl/gl-commands.md#kernel-context-image-and-eviction).
- Word 1 of the image carries flag bits the kernel ORs and clears. What the board
  does with each bit is unknown.
- Whether the board counts the 63 words or its microcode does, and why bit 28
  follows the 63rd word rather than the selection, is unknown.
- `0x011050` across a switch (**established** from `MgrasCtxsw`, IP27 build at `0x7ed8` and IP30 build at `0x7ac0`, same logic in both). The save stores the live value with bits `0x1f8` cleared into the outgoing context (mask `0xfe07`). The tail writes back the incoming context's saved word ORed with bits `0x1e8` of the outgoing context's live value as it stood on entry. Bit 4 (`0x10`, the low-water enable) is outside both masks, so it is zero after a switch whenever the incoming saved word has it clear, which holds for words this save path wrote. Other writers of the saved word were not checked. A software expectation, not a board read.
- The switch does not save or restore the host address generator's table registers (`0x820` to `0x84f`) or the
  raster-engine-interface registers: the kernel writes them only on a client request (slot 2 excepted), the
  63 words carry none of them, and the microcode entry started at `0x4fc` has no index for them. See
  [host transfer tables](host-transfer-tables.md#context-switches-requests-and-exit).

## Buffer swap command

In short: a swap has two halves. The first half (`MgrasSchedSwapBuf`) is a command sequence to the board: the bank
validation token, then `0x3700`, which makes the board raise status bit 10 once the work queued ahead of it has
drained. The second half (`MgrasSchedSwapBufFinish`, run from that interrupt, and `MgrasRetraceHandler` for swap
intervals above 1) is what puts the new frame on the screen: a byte store of the XMAP index (0 for window IDs 0 to 31,
4 for 32 to 39) to `0x071c88`, then a 32-bit store of the window's buffer-select mask to `0x071d80`, taking effect at
retrace. "Frame output" is not a name any shipped routine uses; the select-mask write is the step that changes what
the display shows. The two addresses that look alike are `0x071d80` (the select mask, the swap's address) and
`0x071d00` (the XMAP configuration and revision word, read with index 4 in `MgrasGatherInfo` and written with the
engine-count field at set-up); only `0x071d80` is a swap address. Established from the kernel code; what the board
does with the stores is inferred.

`MgrasSchedSwapBuf` schedules a swap as follows. Established from the code.

1. Under the swap mutex, if the window's swap is already queued for the retrace
   path, return without touching the board.
2. Send the bank-validation token (see [gl-commands.md](../opengl/gl-commands.md)).
   If `0x020010 & 0x401` is set, write `0x401` to `0x011028`.
3. Take the board's swap semaphore and arm a 100-tick watchdog, reported as a swap
   finish timeout. Set bit 10 in the enable word by writing `0x400` to
   `0x011040`. Write `0x3700` to `0x120400`: class 0, opcode `0x37`, no payload.
4. When bit 10 is served, the handler clears its enable, acknowledges `0x401` and
   calls the swap finish. The finish waits for display-bus room (`0x020100` bits
   4:0), writes XMAP index 0 to `0x071c88`, writes the window's swap mask to
   `0x071d80`, cancels the watchdog and releases the semaphore.
5. On the retrace interrupt, the retrace handler reprograms the XMAP registers at
   `0x071c88`, `0x071d80`, `0x071e00` and `0x071e80`, and validates the swapped
   buffers.

Inferred: the `0x3700` word makes the board raise bit 10 once the queue ahead of
it has drained, so the flip is ordered after the rendering. The XMAP buffer
selection takes effect at the retrace, which the
[raster and display notes](../../devices/mgras/two-re.md#scanout-and-window-select-bits) cover.

The header's name for this command, `HQ_TOK_SCHEDULE_SWAP` (a hand-written comment: "buffer swap at the next retrace; raises
command-processor flag 0", [HQ3.h](../../devices/hq3/HQ3.h)), does not say when the board raises bit 10. The kernel's own sequence puts the
interrupt before any retrace: the finish routine runs from it and stores the select mask itself. So whether the board holds bit 10 back
until a retrace or raises it when the queue drains is **unknown** (the page's reading is the drain, inferred); a read of `0x020010` with a
swap queued and the display stopped would settle it.

### The swap finish: which registers it writes and when

Read in the 6.5.30 Octane `mgras_retrace.o` (`MgrasSchedSwapBufFinish`, `MgrasSchedSwapTask`,
`MgrasRetraceHandler`) and in the 6.5.22 Indigo2 builds (IP22 and IP28 `mgras.a`; SHA-256 prefixes
`188ae643e521` and `ce4cd9a23f54`), where the same code runs against the Indigo2 group. **Established** from the
disassembly unless a line says otherwise.

- **One register pair, no second address.** Every mask write the kernel makes to flip a window is a byte
  store of an index to the XMAP index port (`+0x071c88` on an Octane) followed by a 32-bit store of a mask to the
  buffer-select word (`+0x071d80`). Both mask words go to the same address; only the index byte differs. Index 0
  carries a 32-bit mask for window IDs 0 to 31. Index 4 carries the mask for IDs 32 to 39, bit `ID - 32` (the
  routine rejects IDs of 40 and above). On an Indigo2 the same two stores are at `+0x061c88` and `+0x061d80`: the
  XMAP window sits at `+0x60000` from the board base there, not `+0x70000`.
- **A third index-port store restores a user-supplied byte.** After the mask stores, `MgrasSchedSwapTask` (IP30
  `0xbdc` to `0xc40`, IP22 `0xd6c` to `0xd70`), `MgrasRetraceHandler` (IP30 `0x498` to `0x500`) and `MgrasCcvUpdate`
  (IP30 `0x1dfc` to `0x1e60`) load the doubleword at `+224` of the device record and, when it is nonzero, store the byte
  it points to into the index port (`lbu` then `sb`, after the same display-bus room wait). The byte is not 0 or 4.
  `MgrasSetShadowRgn` (`mgras.o` `0x3dc` to `0x4dc`, IP30) sets the pointer to offset 2544 of the 2,552-byte user
  region it checks with `useracc` and maps with `maputokv`. That the byte is the index the client last selected, so
  the kernel puts back what it found, is **inferred**; the user-side writer of that byte was not located.
- **The earlier conflict was a misreading (inferred).** The diagnostic's XMAP test names index 4 of `+0x071d80` the overlay
  buffer select and tests eight bits of it ([raster and display notes](../../devices/mgras/two-re.md#scanout-and-window-select-bits)).
  The kernel's index-4 mask is exactly eight bits (IDs 32 to 39), so the two readings agree if the diagnostic's label is right: the "second mask word"
  is then the overlay buffer select (**inferred**; the kernel names no such buffer, and the label is the diagnostic's own).
  The eight-bit width and the index-4 mask are established from the kernel code. What looked like a second address is the XMAP revision read, which uses index 4
  with the other data port `+0x071d00` (`MgrasGatherInfo`). **Software expectation** for what the board does with
  the bits; nothing in the kernel names a pixel bank.
- **Not the PP1 register.** `PP1.h` lists main and overlay buffer select as PP1 registers `0x17e` and `0x17f`.
  No shipped binary read for this writes them. Neither the 4-byte command header `0x00197e04` nor `0x00197f04`
  occurs in the kernel members (the header `0x00196d04` for register `0x16d`, scanned as a control, occurs in the
  6.5.22 IP28 and IP30 and the 6.5.30 IP27 and IP30 `mgras_init.o` members), and the immediates 382 and 383 occur
  in no kernel member, in the IP28 client `libGLcore.so`, in `libGL.so`, in the X server module or in `glx.so`
  (385, register `0x181`, occurs five times in the client and six in the server module). The IrisGL library
  `libgl.so` stores the literals 382 and 383 into a command buffer at `0xf0b17f8` and `0xf0b1858`; those were not
  read further. Grade: **unknown** whether the PP1 registers exist or alias the XMAP select; **established** that
  the kernel, GL client and X server swap paths do not use them.
- **When.** `MgrasSchedSwapBuf` (first half, above) stores the window ID, the bank-validation result and the swap
  interval, sends `0x3700` and returns. The finish interrupt (bit 10) runs `MgrasSchedSwapBufFinish`, which calls
  the swap task with request code `0x21` (change the select bit, pending), the bank-validation result as the
  new bit value (nonzero sets the window's bit, 0 clears it) and the interval. The task computes a countdown for the
  window: the interval plus a word of the window's swap structure (at `+1132` in the Octane build) less a device word
  (at `+128`); the meaning of those two words is inferred to be the retrace count of the last swap and the current
  retrace count. If the countdown is below 2 and a word of the swap structure (at `+1144`, meaning not decoded) is
  nonzero, the task writes the select registers at once, inside the finish. Otherwise it records the request in the
  window's 40-byte slot (flag `0x20`) and returns, and `MgrasRetraceHandler` (the retrace interrupt) walks the 40 slots,
  applies each slot whose countdown is below 2 and decrements the others. So a swap of interval 1 flips from the finish
  interrupt, and one of interval 2 or more flips from a later retrace interrupt.
- **Flow control before the store.** Both writers first wait for room on the display bus: bits 4:0 of the word at
  `+0x020100` (`+0x070100` on an Indigo2) must read low enough. On the Octane the limit is 13 in the swap task (`(bits + 1) >> 1`
  below 7), 9 before the retrace handler's select writes and 13 before its window-mode writes; on the Indigo2 the swap
  task proceeds when the field is below 5. The retrace handler also waits up to 10 microseconds for bit 19 of
  `+0x020000` to clear. The swap task writes only the mask for its own window ID; the retrace handler, after applying at
  least one slot, writes both masks (index 0, then index 4).
- **Not a rendering barrier.** The retrace handler also applies queued window-mode words (`+0x071e00` main,
  `+0x071e80` overlay, each under index byte `(ID & 0x1f) << 2`) in the same pass, ahead of the select writes. The
  order against rendering comes only from the `0x3700` command and bit 10, as above.

Inferred: the `0x3700` word makes the board raise bit 10 once the queue ahead of it has drained.

## Status bits and waits

What the software waits for, and how long. All entries are software expectations,
so they are inferred for the board.

- `0x020000` bit 1 (pipe idle), set when idle: the kernel's raster-idle wait
  (`MgrasWaitForRSSIdle`) polls it once a microsecond for up to 3,000,000 passes (about 3 s), then logs an error and
  returns. The client's `glFinish` waits without a limit. **Established** for both loops, in the IP22, IP28 and
  IP30 builds; on an Indigo2 the word is at `+0x070000` ([the Indigo2 start-up page](indigo2-host-startup.md#idle-wait-after-glfinish)).
- `0x020000` bit 0 (read-DMA set-up): the kernel's read-DMA set-up writes `0xf200`
  to the board and then waits about 2 s for bit 0, then reports an error
  and does not start the read. The client waits for bit 0 with no limit in all
  three of its builds. Every test of bit 0 in the kernel, the client builds and
  the X server module waits for it to be set. None waits for it to clear. The
  X.Org driver waits for bit 0 after its DMA without first writing `0xf200`. That
  suggests bit 0 reads set whenever the board is idle, not only when asked.
- `0x020000` bit 4: the high-water handler tests it and arms the low-water
  interrupt when it stays clear.
- `0x020008` (`HQ_FIFO_STATUS_OFFSET`): the low byte is the level. The flush
  routine waits for it to fall to the requested level. The empty test in the
  switch requires it to be exactly zero.
- `MgrasInitDMA` waits on the FIFO level with no bound. In the 6.5.30 Octane `mgras_dma.o` (`IP30boot/mgras.a`; the routine's first 0x118 bytes read as disassembly) it loads the word at `0x020008` (offsets 0x9c, 0xc0, 0xd0, 0xe0, 0xf0 and 0x100), keeps the low byte, and the last test (0x100 to 0x108) branches back and reads again while the byte is nonzero. The poll loop (0xc0 to 0x108) holds no counter and no timeout. The decrements at 0x9c to 0xb4 belong to an outer loop that runs at most four times (a5 starts at 4), and that loop does not bound the poll. **Established** as the code; the board's side of the wait is a software expectation, so inferred. The IP28 build under this repository's root has the same wait on a different register: word +4 of the block at `+0x70000`, masked with `0x7f`. That is a different build and board, not one register seen twice.
- `0x020200` (`HQ_GL_DMA_STATUS_OFFSET`): masks in use are `& 0x200` in the switch
  prelude, `& 0x17` for the flush's DMA wait, `& 0x1f` after a DMA completion
  in the diagnostic and `& 0x1eff` in the client's DMA-read wait.
- `0x020100` (`HQ_BUS_STATUS_OFFSET`): the kernel waits for bits 4:0 to show room
  before writing display registers. What the other bits mean is unknown.

Two conclusions follow, both inferred. First, a drained FIFO does not mean that
raster work has finished or that DMA is coherent, because the waits test separate
bits. Second, the drivers wait on status bits and flags instead of stalling the
store, so queued display work runs after the store completes.

**Which waits depend on a status that changes later than the write that provokes it** (shipped software expectations from the code
above, not measurements). Yes, three: the swap finish needs bit 10 to be raised after the `0x3700` command has drained the queue
(a swap is never finished otherwise: the watchdog reports a finish timeout after 100 ticks); the kernel's read-DMA set-up writes
`0xf200` and waits for bit 0, and the client waits for bit 0 without a limit; and the client's query path waits for bit 17
(query ready) after its query is queued. A model that sets these status bits at the write instead of after the queued work has
drained would hide the ordering these waits rely on, and a model that never sets them stalls the swap, the read and the query.
Whether the flip of the window's buffer-select mask is itself observable in a trace: the store to `0x071d80` is a visible
register write at the finish interrupt (swap interval 1) or at a later retrace interrupt (interval 2 or more); that the new
frame appears on the next retrace is inferred. **Unknown: whether the flip is latched at the next retrace or applied at once,
would be settled by capturing scan-out around the store on a board, or by the XMAP data sheet.**

## Further software expectations from the diagnostic and kernel

All values here are what shipped IRIX 6.5.30 software or the Octane standalone diagnostic does (software expectation); none is
a measurement of a board.

- **Retrace vector.** In two guest boots the kernel wrote `0x00110f10` to `0x011070`, so the retrace vector is 17 and the Hub
  pending bit it uses is bit 17 (software expectation). The retrace enable's copy of VC3 register `0x1e` read `0x1e001e00` at boot
  and `0x1e001f00` once the desktop was running: the kernel's own bit 0 set, written through `0x072038`.
- **Retrace handler detail.** `MgrasRetraceHandler` calls the retrace validation for every rendering resource queued for a retrace
  and the video-sync validation when a video-sync waiter is queued; `mgras_attach` connects the four vectors to
  `MgrasGeneralInterrupt`, `mgras_hq4_lowater_intr`, `MgrasRetraceHandler` and `MgrasHQ4ErrInterrupt`; the high-water interrupt
  handler `mgras_hq4_hiwater_intr` tests flag bit 4 and arms the low-water interrupt when set.
- **Octane page list example.** One observed server slot had base `0x261c000c`, count 4, entries `0x25478` to `0x2547b` (the four
  4 KiB frames of one 16 KiB kernel page), high word zero; the control word carried HEART's widget 8 (`0x80000`, or `0x180000`
  while a GL client's slot was open) where the IP27 build carries 9. The word before entry 0 read zero; the first 8 bytes of the
  page were not captured.
- **Identity read.** The diagnostic's HQ4 probe loads the identity from a 32-bit read at widget offset `0x000000`, not `0x000004`,
  the same read the kernel takes the HQ revision from (bits 31:28). A working board is expected to answer that 32-bit read with
  a full identification word: HQ revision 31:28, part 27:12, manufacturer 11:1. Bit 0 and the answer to a 64-bit read are
  **unknown**.
- **Serial-number master timing.** One 32-bit store per bit slot at `0x011098` carries the low-drive time in bits 19:10 and the
  sample offset in bits 9:2; the reader waits for bit 1 (done) and takes the wire level from bit 0. The same routine serves the
  onboard Bridge's master at `0xb4`. A DS2505-class one-wire memory has been suggested for the record, unconfirmed: the chip family on IMPACT boards and the slot timing in time units are **unknown**.
- **Set and clear pairs.** The diagnostic's HQ4 register test names `0x011020` FLAG_SET_PRIV, `0x011030` FLAG_ENAB_SET, `0x011040`
  FLAG_INTR_ENAB_SET and `0x011050` STAT_INTR_ENAB_SET, and before reading each writes all ones to the register 8 bytes above it.
  That pattern suggests `0x011058` is the clear port of the second-level enable (not a pending clear), `0x011038` the clear port
  of `0x011030` and `0x011048` the clear port of `0x011040`, which the kernel's use agrees with (**inferred**: the test's checking
  routine only prints, so this is a pairing from the access pattern, not a named register). The test also names widget `0x000028`
  the request timeout (mask `0xfffff`), `0x000030` and `0x000038` the interrupt destination high and low words, and `0x040078` the
  flow-control timeout (mask `0x3ff`).
- **Secondary FIFO.** The diagnostic writes raster registers through `0x130400` as a header
  `((reg | 0x1800) & 0x1fff) << 8 | 0x00400004` and one data word; the execute form adds `0x400` to the register; the register
  field is bits 9:0 of the register number. In the 16:8:8 header framing that is class `0x58` or `0x59` (state) and `0x5c` or `0x5d`
  (execute): the main port's raster classes with bit 22 set, as the kernel's DMA-mapping class `0x48` is the main port's
  descriptor class `0x08` with bit 22 set. So the port is not only a DMA-mapping window. What bit 22 selects is **unknown**.
  Class `0x48` is a separate register file (the DMA-mapping descriptors) and is not an alias of the main port.
- **Completion and bring-up.** DMA completion polls `0x020200 & 0x1f` to zero, then `0x020000` bit 1 (RSS idle) to set. The shared
  bring-up writes `0x011000 = 0x108d` and `0x011008 = 0x765b900f` as the kernel does, waits for the FIFO level below `0x70`, writes
  the 64-bit word `0x65781` to `0x120400` and reads the RE4 revision from `0x02c578` bits 7:4.
- **Link reset.** The diagnostic's link reset writes 1 to the Crossbow link-reset register of the board's port and touches
  nothing on the widget; link liveness is read from the Crossbow link status (widget present, bit 5) and auxiliary status
  (alive, bit 31). Both belong to the Crossbow contract.
- **Routine addresses.** In the IRIX 6.5.30 IP27 kernel read for this contract: `MgrasCtxsw` `0xc0000000003f8b68`,
  `MgrasGeneralInterrupt` `0xc0000000003f9048`, `MgrasSchedSwapBuf` `0xc0000000003ff3d4`, `MgrasSchedSwapBufFinish`
  `0xc0000000003ff5a8`, `MgrasSchedSwapTask` `0xc0000000003fecc4`, `MgrasPcxSwap` `0xc0000000003f5010`, `MgrasValidateBanks`
  `0xc0000000003f4308`, `MgrasValidateClip` `0xc0000000003f4448`, `MgrasFlushHQ3` `0xc0000000003f0d4c`, `MgrasFlushHQ3Poll`
  `0xc0000000003f0c90`, `MgrasRetraceHandler` `0xc0000000003fe4b8`, `MgrasEnableRetraceInterrupts` `0xc0000000003efb94`,
  `mgras_hq4_hiwater_intr` `0xc0000000003f88e4`, `MgrasInitialize` `0xc0000000003f2994`, `MgrasWaitForRSSIdle`
  `0xc0000000004041c8`, `WAIT_FOR_RE_SYNC` `0xc00000000040318c`. Within `MgrasValidateBanks`, the code at `0xc0000000003f4364`
  ORs `0x04000000` into the context's flags word 1 and the code at `0xc0000000003f46a8` ORs `0x20000000`; the context allocator
  at `0xc0000000003f38c8` ORs `0xc0000000`. These addresses are from an earlier link of the kernel than the copy the rest of this
  page cites; the routine roles agree, the addresses of the current copy are not re-derived. In the Octane diagnostic the
  HQ4 probe is at `0xa80000002087ac88` (identity load at `0xa80000002087acec`), serial-record readers at `0xa80000002084b42c`
  and `0xa800000020886f90` (the PROM's gather routine is at `0x9fc3b6cc` and its bit-slot routine at `0x9fc6d72c`), link reset
  at `0xa80000002087aed4`, register test at `0xa800000020886740`, secondary-FIFO writer at `0xa800000020824e3c`, FIFO thresholds at
  `0xa80000002083f6bc`, DMA completion at `0xa800000020828f68` and the shared bring-up at `0xa8000000208a9750`.

## Flag bit 20 (`0x100000`) in the flags word

Software expectation, read from the 6.5.30 IP27 `mgras.a` objects (every member scanned for accesses to `0x020010` and
`0x020018`; the scan follows addresses built in one function, so a pointer built elsewhere would be missed).

- **Set.** `MgrasValidateBanks` and `MgrasValidateClip` each store `0x100000` to `0x020010` after the register tokens they
  send. The client sets it itself after `glFlush`'s `0x00003600` token ([gl-commands.md](../opengl/gl-commands.md)).
- **Tested and cleared.** `MgrasPcxSwap` drains the FIFO, reads `0x020010` once and runs its body only when bit 20 is set,
  then clears it by storing `0x100000` to `0x020018` and drains again. So the clear comes after the first drain and before
  the second.
- **Nothing waits on it.** No loop in any member polls bit 20. The loops on this word test bit 16 (`__glMgrWaitForDMAWrite`)
  and bit 17 (`__Mgr_ReturnMode`); the other clears of `0x020018` are `0x20000` (`MgrasGatherInfo`, `__Mgr_ReturnMode`) and
  `0x10000` (`MgrasRestoreTexData`). `mgras_hqlook` only prints the word.

What bit 20 means on the board is unknown; a board read around a swap with and without the bit set would settle it.

## FIFO thresholds

The diagnostic's start-up writes, in order, are: `0x060008` = 2, then
`0x040000` = `0x28`, `0x040008` = `0x14`, `0x040010` = `0x0a`, `0x040020` = `0x28`,
`0x040028` = `0x14` and `0x040030` = `0x0a`. Only `0x040008` has a named role,
from the kernel's flush routine. The others are software expectations, and their
roles are inferred from the layout. The diagnostic also tests the flow-control
timeout at `0x040078` with mask `0x3ff`. Its register test names only these
registers and does not give their reset values.

Two different programs write these six registers, with different values, so the thresholds are not a disagreement between
pages but a difference between software. The Octane standalone diagnostic writes the values above. IRIX's host-interface
init (`MgrasInitHQ`, IP30 and IP27 6.5.22 and 6.5.30 kernel objects), the PROM that runs the same routine, and OpenBSD's
`impact_setup` write `0x040000` = `0x47`, `0x040008` = `0x14`, `0x040010` = `0x64`, `0x040020` = `0x40`, `0x040028` = `0x10` and
`0x040030` = 0 (software expectation; see [the PROM handoff](../../devices/mgras/prom-handoff.md) and
[the interrupt and HQ3 group page](interrupts-and-hq3-group.md)). Neither set is a reset value, and
which one the board needs is **unknown**; it would be settled by a board or model run that drives the FIFO past each mark.

The flush routine raises the low-water level and enables the low-water interrupt
before it sleeps, then returns the level to `0x14` on wake. Which service routine
releases the flush's semaphore is not settled. The high-water handler's reading of
how it releases that semaphore was not followed.

The widget registers that the diagnostic also names, the request timeout and the
interrupt destination words, belong to the crossbow contract, not this page.

## Flow-control words

Three stored words next to the thresholds belong to the host's graphics flow control (the `gfx_flow_*` kernel routines that
count a CPU's outstanding stores to the board). The kernel writes them; the only one it loads back is `0x040070`, in the
read-modify-write below, and no routine read for this page loads `0x040068` or `0x040078`.

- `0x040078`: the kernel writes 100 at board set-up in the 6.5.30 Octane object (`MgrasInitialize`, `mgras.o` in `IP30boot/mgras.a`, store at `0x1d84`) and
  all ones in the 6.5.30 Origin kernel (the matching store at `0xc0000000003827c0` of `unix.IP27`). Established as the stores. The
  diagnostic tests it with mask `0x3ff` (above), so how many of the stored bits the register keeps is unknown.
- `0x040070`: at set-up the kernel stores `(master << 8) | (tag << 3) | 0x1000`, where `master` is the byte that
  `mgras_attach` takes from `xwidget_info_masterid_get` (the crosstalk widget that owns the board; `0x1d90` in `MgrasInitialize`) and `tag` is
  what `gfx_flow_credit_tnum_get` returns. After every `gfx_flow_attach_me` the kernel reads the word back, replaces bits 7:3 with that
  tag and stores it (the mask is `0xffffff07`, so the other bits, including bit 12, stay). Those are `MgrasValidateEramRes`, `MgrasStart`,
  `MgrasDestroyDDRN`, `MgrasMapGfx`, `MgrasPcxSwap`, `MgrasResume` and `MgrasCtxsw` in the 6.5.30 Octane object (loads at `0x1554`, `0x20c4`, `0x2f98`,
  `0x3b7c`, `0x3f18`, `0x52a4` and `0x7ef0`). The tag is the constant 17 in the 6.5.30 Origin kernel (`gfx_flow_credit_tnum_get` at `0xc0000000003964b4`), and in the
  6.5.30 Octane kernel (SHA-256 `607a432f441d15f747d34d593a115c691bf87bcd16275114be894db31fae125b`, `unix.IP30` at `0xa80000002038f664`) a word of the flow record plus 24.
  Established as the stores and the field positions. That bits 7:3 hold a transaction tag the board returns with its flow-control
  credits and bits 15:8 name the host widget those credits go to is inferred from the routine names and the field positions; what bit 12 does is unknown.
- `0x040068`: stored 0 at set-up and after every attach above, and 1 once in `MgrasCtxsw` (`0x7fd0`) just before `gfx_flow_detach_me`.
  Both kernels' `gfx_flow_detach_requires_credit_flow_disable` returns 1. So bit 0 reads as "credit flow disabled" while no CPU is attached; inferred
  from those names, since no routine reads the word. A model trace shows the OpenGL client's query poll loop touching it once per pass ([the client command details](../opengl/gl-command-details.md)); the loop was not read here, so what that access does is unknown.

A model can keep all three as stored words that read back what was written. The roles would be settled by reading the
host-interface program's flow-control code or by the flow-control section of a data sheet; neither is held.

## Octane page list

A DMA source-mapping list on Octane is an array of 32-bit words. Each word is a
4 KiB page-frame number. The Linux IMPACTSR driver keeps its table this way,
starting at offset 0 of its allocation, and programs the same slot registers as
IRIX. The layout is a software expectation, so it is inferred for the board. The driver is Stanislaw Skowronek's Linux
IMPACTSR framebuffer driver for Octane, as posted to the linux-mips list in "SGI Octane (IP30) Patches, Part two, Octane
core" (Kumba, 31 July 2008, Message-ID `48914C74.6090309@gentoo.org`): its table is an array of 32-bit words from offset 0 of
its allocation. It was reverse-engineered against IRIX's X server, so it is not independent of IRIX's software expectation,
but it ran on real Octanes.

The IP27 build's table entries are 64 bits wide, not 32: the 6.5.30 `mgras_dma.o` of that build stores eight-byte entries
and the IP30 build four-byte entries ([hq4-image-write.md](hq4-image-write.md)). IRIX writes `0x00290000` to register
`0x040918` in its IP27 build (a 9 in bits 19:16, the master hub's widget number, over bit 21) and `0x00680000` in its IP30
build. The Linux driver is reported to write the second value too (not re-read). Bit 22, set only in the IP30 build and
called a compatibility mode in the Octane diagnostic, is now the leading candidate for the entry-size selector: clear for
64-bit entries, set for 32-bit entries. Inferred. A board or model run that flips only that bit would settle it.

## Identity and serial record

- The first board word, the identity read at 0x000000, carries the HQ revision in
  bits 31:28 (see [board-identity.md](../../devices/mgras/board-identity.md)). The
  diagnostic's HQ4 probe accepts part `0xc003` at bits 27:12 and manufacturer
  `0x2aa` at bits 11:1. It also warns that a widget revision below 2 is a prototype.
  These are software expectations, so they are inferred.
- Bit 0 of that word and the 64-bit read of the same location are unknown. The
  production revision at address 0x000004 is also unknown.
- The stock Octane PROM and the diagnostic both read the board's serial-number
  record through the one-wire master at `0x011098`. A bit slot is a 32-bit store,
  and the reader waits for bit 1, then takes the wire level from bit 0. The routine
  is established from the PROM's and the diagnostic's code. The chip family on
  IMPACT boards is unknown.
- The PROM reads the record's name field to name the board's generation. The name
  `MOT` sets the GE revision field to 3 and `GM` sets it to 1. Any other name sets
  it to `0xff`, which the PROM also prints as an E-series name.
- The diagnostic prints the record's part, name and barcode as the faulty field
  replaceable unit.

## A command cut short

Question: what the board does when the stream stops inside a command, for example when a bug check halts a CPU between two stores of one command. Labels follow the legend above. Sources: the IP30 6.5.30 `mgras.a` members `mgras.o`, `mgras_init.o` and `mgras_tport.o`, disassembled with relocations for this section (the disassembly committed under `software/kernel/disasm` is the Indigo2 build: its `MgrasReset` toggles a reset byte in the system board, which the Octane build does not), and the 6.5.7 standalone graphics library that the kernel text port is built from (its text port, board initialisation and internal header).

- **Two kinds of stream share one window, established from the emitters.** Numeric packets are single 64-bit stores: the register selector in bits 48:40 and an execute mark in bit 50 ([2d-transactions.md](../../devices/re4/2d-transactions.md)). GL commands are 32-bit words with a header that carries a byte count ([gl-commands.md](../opengl/gl-commands.md), "Word framing"), and a 64-bit store to the port counts as two stream words, so a numeric packet is also two words of the same stream. Which decode the board applies to a word it finds where a header was expected is **unknown**, as the reconciling note in that page already says.
- **A numeric sequence cut before its execute only stages registers, inferred.** Every kernel and PROM text port drawing primitive re-writes its geometry and fill mode before its execute store: the box fill writes the block corners and the fill mode, the point its position and fill mode, the glyph its fill mode and block corners (`MgrasTpSboxfi`, `MgrasTpPnt2i`, `MgrasTpDrawbitmap` in the 6.5.7 source, read in full; the IP30 `MgrasTpInit` read in full). So a sequence that ends before its execute leaves staged geometry that the next primitive overwrites. State set once is not rewritten per primitive: the colour index (`MgrasTpColor`, one store) and the screen masks, window mode, PP1 fill mode and pixel command (`MgrasTpInit`, five stores). A cut inside `MgrasTpInit` leaves those half set, and only another `MgrasTpInit` repairs them. The exception is a glyph: its rows are pairs of character stores (the first stages, the second executes) inside a block that the glyph's own set-up opened, so a cut inside a glyph leaves a character block open. **Unknown:** what a new block set-up does to an open block; **inferred** that it restarts it, because fill mode, block corners and an execute begin every primitive and nothing else is ever set before drawing.
- **A GL command cut short, board behaviour unknown.** The header's byte count decides how many following words belong to the command. If the board counts bytes and the stream stops short, the next words, whatever they are, are taken as payload. No source, shipped code or document says whether the board does that, waits, or times out. Nothing closes a stream ([gl-commands.md](../opengl/gl-commands.md)).
- **No shipped code completes or abandons a cut command, established for what was read.** A scan of the IP30 `mgras.o` for the high-half constant of the command window (`0x120400`) finds it only in `MgrasAttach`, `MgrasCtxsw`, `MgrasEramRead`, `MgrasEramWrite`, `MgrasMapGfx`, `MgrasPcxSwap`, `MgrasStart`, `MgrasValidateBanks`, `MgrasValidateClip` and `MgrasValidateEramRes`; the suspend, resume, exit and DDRN-destroy routines are not among them. (A scan, not a read of every body. `MgrasExit`'s call list was read: it takes locks and semaphores, unmaps user pages and destroys DMA state.) A static call walk from `MgrasExit`, `MgrasSuspend`, `MgrasResume` and `MgrasReleaseGfxSema` reaches none of those store sites. `MgrasDestroyDDRN` does: when the board's error count is zero and the destroyed context is the board's current one, it calls `MgrasCtxsw` (the call at 0x2fe8) with the record embedded in the board at +440 as the incoming context, **inferred** to be the default context. So a destroy of the running context sends the whole context-switch transaction above, ending in `0x0000f400` for the default context, behind whatever the stream held. That switches away from a context that may be mid-command and does not finish the command; what the board does with it is the same unknown as below.
- **What IRIX does when the stream stops draining, established.** `mgras_fifotimer` arms a timer of 100 ticks that re-arms itself with a count of 15; `mgras_fifotimeout` counts down and at the last step calls `mgras_error`. That routine logs, runs a thread scan carrying the number 9 (a kill, **established**: the callback is the one the Odyssey teardown uses, whose 6.5.7 source passes `SIGKILL`, and `SIGKILL` is 9 in the IRIX signal header) and calls the retrace validate and init routines. It does not reset the board. The 15 second figure is `HQ3_CFIFO_TIMEOUT` in the 6.5.7 header. The context switch has its own 100-tick watchdog, and the flush waits at most 1 ms for the FIFO level to reach zero (above). So, as on the Odyssey board, the only answer to a stream IRIX cannot finish is to kill the board's users. A reset comes afterwards only if the killed threads include the board manager, whose exit runs the path in the next section (**inferred** that the kill reaches the manager).
- **What the diagnostic's own exerciser program shows (software expectation, I3).** The diagnostic's host-interface tests send a header with a payload byte count, then feed the payload one word at a time: after each word they poll the program counter until it reaches the next marked address, then read a general register through a data window and compare. A second test sends counts that put the FIFO level between and above its high and low marks and releases the payload one word per host flag. So the tests assume that the sequencer takes FIFO words in step with the host and holds its counter when the FIFO has none. That is the exerciser program the tests download (the stall bit is set around the download and cleared to run it), not SGI's production program, whose handlers are not decoded; that the production program waits the same way on an empty FIFO is **inferred** (same sequencer, same FIFO). That the program then reads the next words, whatever they are, as the rest of the cut payload is **inferred** from the header carrying a byte count and nothing carrying an end.
- **Numeric packets cannot be cut between header and payload, inferred.** A numeric packet is one 64-bit store (header and payload together) and the library's comment calls such single writes "fastpath" commands that take two FIFO slots. A CPU that halts between instructions has either sent the whole packet or none of it. What can be cut: a control command of the diagnostic's form, even with a four-byte payload, because it is sent as two 32-bit stores (header, then payload) and a halt between them leaves a header with no payload; longer control commands (the table-base commands carry eight bytes in two or three stores); a pixel command or burst row (header, then many stores); and any GL command.
- **What a reset leaves behind, established value, inferred effect.** `MgrasReset` writes `0x108d` to the host-interface configuration word. That store, not the link reset itself, is what sets the program's stall bit (bit 3), so after the reset the program is stalled wherever it was, with its counter and any half-read command unspecified (the reset effect on the counter is **unknown**). `MgrasStart` is the only kernel-object code that clears the bit (the diagnostics clear it too, to run their exerciser), so a GL stream after a take-back needs the whole start path (host-interface program and geometry engines are not reloaded by the reset; whether their RAM survives a link reset is **unknown**, see the open questions).
- **A test that would settle the hardware outcome.** The counter is readable (offset `0x046000` on the Indigo2 group; the XIO group's offset is unknown). With the production program loaded and running, send a header with a byte count of N and fewer than N payload words; read the counter and the status and busy words (`0x020000`, `0x020008`) twice; then send the missing words (the program should finish the command) and, in a second run, a fresh header (to see whether it is taken as payload); then link-reset and compare. Needs a board or a model of the board's input logic; a physical run is for the proposal step.
- **Hardware outcome, unknown.** Routes tried: the exit, suspend, DDRN-destroy and timeout paths above, the 6.5.7 library, the HQ4 pages in this repository. **Test that settles it:** the host-interface microcode's handling of a command header and of an empty FIFO. The Octane image `hq3_revB_HQ4.bin` (with its `.u` listing, in the 6.5 media) is held but this repository has only a container reader and three instruction forms for it (`retools/tools/gr4/hq_ucode_disasm.py`: the 512-entry token table, jump, immediate load and move), not enough to follow a header handler, so this has not been read; a full instruction-set decoder would settle whether the microcode stalls on an empty FIFO. The input logic in front of the microcode, if it frames words at all, is not microcode and needs a model of the board. A physical test would be a last resort through the proposal step. Nothing in the diagnostic's source, documents or the 6.5.22 and 6.5.30 kernel objects states the outcome.
- **What the shipped library does to clear a board it knows nothing about, established (6.5.7 source, `MgrasReset`, HQ4 branches).** It resets the board's crosstalk link before anything else: on an Octane it writes the crossbow port's link-reset register (one shot, the source says 4 core clocks) and waits 1 ms; on an Origin it writes the register for the board's widget. The comment above the call says that a link reset takes the graphics board with it. It then restores the link and widget control words, re-initialises the display-bus controls, releases the raster engine and pixel processors (board configuration word `REPP_RESET` bit), and writes the host-interface defaults. Nothing in the library tries to complete or flush a command; the reset is the only thing standing between a half-sent command and the next one. That the reset discards a half-received command is **inferred** from that comment; that it is enough without the later steps is **unknown**: no shipped path runs the reset alone.
- **Is the whole take-back needed (I3), answer: unknown, with the shortest evidence-backed order.** What is established: IRIX never runs less than the whole chain. The diagnostic's own board set-up probes the port, resets the link, waits 1 ms, writes the widget control word, runs its graphics set-up macro and reads the board versions. No host-interface or raster back-end initialisation was seen in that routine (the macro's body was not read). Its comment on the delay says a shorter wait leaves the reset only partly done, which caused trouble for real-time DMA. What is inferred: the link reset is the step that discards a half-received command (the library's comment says it resets the board), and the stall comes from the configuration-word stores after the link reset (previous bullet), so no later numeric packet reaches a running program. What is unknown: whether the reset alone restores the host-interface FIFO marks, delays, flags and the formatter mode (the PROM writes them again every time, and reset values are unknown), and whether the raster back end's work (DAC, synchronisation, timing, the clear) is needed after it. So the evidence supports the PROM's order as the safe take-back and does not support a shorter one. **Determined by:** the model or board run of both orders in the next section.
- **Is the whole take-back needed, answered from the PROM's order.** The PROM runs it all, in `mgrasInitBoard`: flow-control off (IP30), `MgrasReset`, info or display-bus controls and XMAP, the default timing, `MgrasInitHQ`, `MgrasInitRasterBackend`, then the text port's own set-up. What a text port itself needs after a reset is the five numeric stores and the XMAP/DIB writes of `MgrasTpInit` (screen masks, window mode, PP1 fill mode for 8-bit colour index, pixel command, DID 0 main mode, display enable); the reset has already restored the host-interface defaults. Which of the timing, raster-back-end and RDRAM-synchronisation steps in between a text port can do without is **unknown** (see the next section for the test).
- **What a cut command does, by kind (I3 answer).** None of this is a board result.
  - A numeric packet is one 64-bit store and cannot be cut (inferred, above).
  - A control or pixel command taken by the hardware command decoder (to the raster-engine interface, the address generator or the formatter): **software expectation** that the decoder holds the command open and waits for the missing payload, with its own busy bit and the destination's set, and treats later words as payload, with no timeout. Basis: the host-interface level-2 test plan has a decoder test for each destination that sends a control command, then a pixel command, with no data and expects the decoder's and the destination's busy bits to show. It treats the decoder as a hardware block ahead of the microcode parser. That is a plan, not a pass, and the production decoder's behaviour on a count that runs past the end of the stream is not stated anywhere read.
  - A GL token for the program: a software expectation of the diagnostic's exerciser that the program waits word by word; the production program is inferred to do the same (above).
  - What clears one: the plan expects a context switch to empty the command FIFO even when the parser is stalled with words queued (software expectation). The shipped library's link reset is the only reset path and is inferred to discard the command (above). Whether a half-received command leaves the FIFO level above zero is unknown, so an unbounded drain wait that follows a cut command might or might not return. The take-back runs `MgrasInitHQ`, whose `MgrasInitDMA` waits without a limit for level zero, only after the link reset, which is what is expected to make that wait safe.
- **Design consequence.** Do not pad and do not resynchronise. After a bug check treat the stream as lost and reset the board before drawing (next section).

## Taking the board back after a crash or a lost manager

Question: how software takes the head back for a panic or STOP screen, and what IRIX's own console path does on an IMPACT board. Sources as above, plus the kernel's panic-print and console code and the IP30 `gfx.o` and `htport.o`; the Odyssey half of this answer is in that repository's board reset page.

**The path IRIX takes, established.**

1. A panic stops the other processors and calls `dopromreset(1)`, which calls `cn_init(1, 0)` once. Console output then goes through `tpcons_write` to the chosen text port. The same `cn_init(0, 1)` runs when the board manager (the X server) goes away (`GfxUnmanage`, IP30 `gfx.o`, read in full, on the branch where a word of the manager record is zero).
2. `cn_init` calls `gfx_earlyinit`, which on IP30 calls the Odyssey probe and then `mgras_earlyinit`, with no test of either result. The Odyssey probe returns at once for a serial console; `mgras_earlyinit` has no serial-console exit.
3. `mgras_earlyinit` (IP30 `mgras_init.o`, read in full): a global word that starts at 1 and is cleared on return selects the first-call path (the 6.5.7 source has a `firsttime` flag with the same initial value, used only for the crossbow revision check; that the word is the same flag is **inferred**, and the binary's other uses of it are an addition to the source). On the first call it calls `Mgras_FC_Disable` (the 6.5.7 `mgrasInitBoard` carries the comment "disable flow control" beside the same call; its effect, clearing two bits of a HEART register, is **inferred** to take the HEART credit counter out of the write path) and then, for each board found (three slots in the binary, two in the source), stores 255 into a byte of the board's info record and calls `mgrasInitBoard`. On every later call, which is the panic and lost-manager case, it skips `Mgras_FC_Disable` and calls `mgrasInitBoard` for the first board found only; the other boards get two halfword fields cleared and the byte set. Either way it registers the first board with the text port. There is no panic test and no "already initialised" test, so the first board is always reset and re-initialised.
4. `mgrasInitBoard` (IP30 6.5.30 `mgras_init.o`, read in full): every call in code order, repeats included: `MgrasReset`, `MgrasInitDCBctrl`, `mgrasConfigureXMAP`, `MgrasRecordTiming`, `MgrasCalcScreenSize`, `MgrasInitHQ`, `MgrasInitRasterBackend`, `MgrasGatherInfo`, `MgrasRecordTiming`, `MgrasCalcScreenSize`, `mgras_i2cDcbProbe`. The calls sit under conditional and back branches, so this is the static order, not one path. Then the board-initialised flags.
5. `MgrasReset` (IP30, read in full): for a board with a registered widget it calls `xwidget_reset`; otherwise it writes the crossbow port's link-reset word, waits 1 ms and restores the link control word. Either way it then restores the widget control word (a store in the delay slot of the `MgrasInitDCBctrl` call, so it executes before that routine's first store) and runs `MgrasInitDCBctrl`, polls the bus-status word at `0x020100` until ((bits 4:0) + 1) >> 1 is below 8 (no limit), and stores `0x40000000` to `0x072408`, `0x108d` to `0x011000` and `0x765b900f` to `0x011008`. `0x072408` is the board configuration word (`BOARD_CONFIG_OFFSET`; the same `0x40000000` store opens the timing load in [display-timing.md](display-timing.md)), and `0x011000` and `0x011008` are in the interrupt table above. By call order the 6.5.7 source names the last two as the HQ configuration word (`mgras_hqSetHQConfig`, `0x011000`) and the GIO configuration word (`mgras_hqSetGIOConfig`, `0x011008`; the name is inherited from the Indigo2 board): `MgrasInitHQ` calls the same pair, and the IP30 object stores `0x108c` ORed with the geometry-engine count, then `0x765b900f`, to the same two offsets, so `0x108d` differs from `0x108c` only in bit 0, which the source's `HQ3_NUMGE_MASK` covers (**inferred**; the macros and `HQ3_HQ_CONFIG_DEFAULT` are not held). `MgrasInitHQ` then rewrites `0x011000` with the count 0. What the field values select is **unknown**.
6. `MgrasInitHQ` with no geometry engines and `MgrasInitRasterBackend` run next, as recorded for the PROM ([prom-handoff.md](../../devices/mgras/prom-handoff.md), steps 2 to 4: the FIFO thresholds `0x47`, `0x14`, `0x64`, `0x40`, `0x10`, `0`, flags and interrupt enables cleared, DAC, raster and pixel-processor synchronisation, timing table, VC3, XMAP, raster state, the screen cleared). That page took them from the 6.5.7 source. The IP30 6.5.30 `MgrasInitHQ` was read here and writes the same six thresholds; the 6.5.30 `MgrasInitRasterBackend` was not read.
7. `tp_init` then calls `htp_reinit`, which is `htp_init`: it calls the board's `MgrasTpInit`, then redraws the text port. `MgrasTpInit` (IP30, read in full) first tests the board's initialised flag, which `MgrasReset` clears and `mgrasInitBoard` sets, and calls `Mgras_FC_Disable` and `mgrasInitBoard` when it is clear (the 6.5.7 source calls `mgrasInitBoard` there, with `Mgras_FC_Disable` inside it); in this chain the flag is already set. It then polls the command FIFO level (low byte of `0x020008`, wait until below 112, no limit) before each of five 64-bit stores to `0x120400`: the two screen-mask limits (width and height minus 1), then three more numeric stores that match the source's `pp1winmode`, PP1 fill mode for 8-bit colour index and pixel command. It then waits for the bus-status fill to fall below 5 and makes DCB-window stores (in order: byte 0 at `0x071c88`, 0 at `0x071e00`, byte 12 at `0x071c88`, 443 at `0x071f00`) that the 6.5.7 source performs as the window-ID-0 main mode and the display-enable bit; the pairing of those offsets with names is **inferred**. It ends by setting a flag byte when the monitor ID is 130.

**Known console mode after recovery, established (source), the object's order matching:** window ID 0 in 8-bit colour index, screen mask at the full screen, the display-enable bit of the DIB control word set, the default timing for the monitor ID. The colour map and the screen are not the PROM's: `htp_init` (IP30 `htport.o`) calls `txMapcolors` and `txClear` after the board's text port set-up, and `MgrasInitRasterBackend` clears the screen before that.

**What an NT STOP-screen backend should do, design.** The PROM's sequence, in order: on the first call only on IP30, the flow-control disable; the link reset (host side) and the `MgrasReset` stores; then the display-bus-control and window-mapper (XMAP) configure, or the info gather on the first call; the default timing; `MgrasInitHQ` with no engines; the raster back end; then the text port state. Bound the unbounded polls (bus-status fill, FIFO level, any status wait), do not use the driver's flow control or locks, and write the text with the numeric packets of [2d-transactions.md](../../devices/re4/2d-transactions.md). **Unknown:** whether the board needs the whole back-end re-initialisation (DAC, RDRAM synchronisation, timing) or only the reset and the text port's own set-up; IRIX always does all of it, and its cost (the synchronisation and the full-screen clear) was not measured. **Test:** a model run of both orders, or the proposal step for a board.

### The shortest take-back the software itself uses (I3 answer)

**Established: every path is the whole chain, and none is shorter.** Both kernels' console take-back goes through the same routines in the same order; the IO6 PROM's install path was not read.

- **Entry points.** A panic (`dopromreset`, `cn_init(1, 0)`) and the loss of the board manager (`GfxUnmanage`, `cn_init(0, 1)`) both reach `gfx_earlyinit` and so `mgras_earlyinit`, as above. The only caller of `cn_init` in the Octane `gfx.o` is `GfxUnmanage`; the Octane `htport.o` calls `htp_init` only from `htp_reinit`. Callers of those two outside the graphics objects were not searched.
- **Origin.** The 6.5.30 IP27 `mgras_earlyinit` (`mgras_init.o`, text 0x374) has the Octane routine's shape: the same first-call word, a loop over three board slots, `mgrasInitBoard` for each (for the first board only after the first call), and registration with the text port. It has no `Mgras_FC_Disable` call, which the Octane one makes on the first call only (text 0x2d0). The relocations of both builds' `mgrasInitBoard` (IP27 text 0xb08, IP30 0x9d8) give one order: `MgrasReset`, `MgrasInitDCBctrl`, `mgrasConfigureXMAP`, `MgrasRecordTiming`, `MgrasCalcScreenSize`, `MgrasInitHQ`, `MgrasInitRasterBackend`; the first call runs the info gather in place of the display-bus-control and XMAP steps. Established for the call order. The bodies of `MgrasReset`, `MgrasInitDCBctrl`, `MgrasSetTiming` and the DAC and VC3 routines of both 6.5.30 builds are in [default video bring-up](default-video-bringup.md).
- **The Octane routine's calls in code order, with repeats.** **Established** for the order (relocations of the 6.5.30 IP30 `mgras_init.o`, `mgrasInitBoard` at text 0x9d8; the branches between the calls were not followed, so which of them run on a first call and which on later calls is not shown by this list): `MgrasReset` (0xa10), `MgrasInitDCBctrl` (0xa24), `mgrasConfigureXMAP` (0xa30), `MgrasRecordTiming` (0xab4), `MgrasCalcScreenSize` (0xac8), `MgrasInitHQ` (0xadc), `MgrasInitRasterBackend` (0xae8), `MgrasGatherInfo` (0xb14), `MgrasRecordTiming` (0xb34), `MgrasCalcScreenSize` (0xb48), `mgras_i2cDcbProbe` (0xb5c). The timing pair appears twice and the monitor-bus probe comes last. The seven-call order in the previous item leaves out the gather, the second timing pair and the probe.
- **The raster back end, read from relocations.** `MgrasInitRasterBackend` (IP27 text 0x15a4, IP30 0x14a8) calls, in both 6.5.30 builds and in this order: the board-index lookup, `MgrasInitDac`, `MgrasSyncREPPs`, `MgrasSyncPPRDRAMs`, `MgrasSetTiming`, `MgrasInitVC3`, `MgrasInitXMAP`, `MgrasInitCCR`, `MgrasInitRSS`, `MgrasInitCMAP`, `MgrasBlankScreen`, then `mgras_i2cProbe` and `mgras_validate_ddc_data` (the monitor's identity read). Established for the order. Bodies, and so what each step costs, were not read.
- **The initial-state routine includes the address-generator set-up.** `MgrasInitHQ` calls `MgrasInitDMA` in every 6.5.30 and 6.5.22 build checked (see [hq4-image-write.md](hq4-image-write.md#control-commands-with-no-program)). The take-back therefore also sends the address generator's register commands and waits without a limit for the command FIFO to drain.
- **Is a shorter order enough? Unknown.** No shipped path runs less than this chain, so no shipped code shows that a shorter order works. The only reason found for any step is the reset: the library says a link reset takes the whole board with it, so the later steps re-establish what it cleared, and without a reset (the board still in the state the driver left) they would have nothing to re-establish. That is **inferred** from the library's comment and from the way every step sits after the reset. Whether a take-back with no link reset works after a cut command, and which of the synchronisation, timing and colour-map steps a text port can skip, is not shown by any code. What a text port itself needs after the chain is `MgrasTpInit`'s five numeric stores and display-bus writes (above); no path was seen that runs it alone.
- **Stop-screen order, as the software would run it.** The numbered path above (the PROM's order): flow-control disable on the Octane first call, link reset and the reset stores, display-bus controls and XMAP, default timing, `MgrasInitHQ`, the raster back end in the order just given, then the text port's set-up. Bound every unbounded poll when adapting it (bus status, FIFO level, the drain wait in `MgrasInitDMA`).


## Still unknown, and what would settle it

- What the board does with a control or pixel command whose payload stops short, and whether a half-received command leaves the FIFO level above zero. Settled by: sending a header with a byte count of N and fewer than N payload words to a board or a model, reading the busy words (`0x020000`, `0x020008`) and, where the counter is readable, the program counter, then sending the missing words and, separately, a fresh header (the test is in "A command cut short").
- Whether a take-back shorter than the full chain (no link reset, or a reset without the raster back end) shows a readable text screen after a cut command and after a lost manager. Settled by: a model run of the reduced orders, or the proposal step for a board. The costs of the synchronisation steps (`MgrasSyncREPPs`, `MgrasSyncPPRDRAMs`) and of the monitor read were not measured, and the bodies of the 6.5.30 back-end routines were not read.
- What a half-sent command leaves in the sequencer's registers after a link reset. Settled by: the same run, reading the program counter after the reset.
- What the status words `0x020000`, `0x020008` and `0x020100` report while
  queued display work runs, and whether bit 0 of `0x020000` clears, and when. Only
  a board read during that work would settle these.
- Whether the flag clear written in the middle of queued FIFO words takes effect
  before or after those words.
- Whether bit 19 is raised by the selection alone and bit 28 by the 63rd word
  alone. Only a board can separate them.
- The entry-size selector for page lists (see above and [hq4-image-write.md](hq4-image-write.md), which also gives the DMA sequence, the
  host address forms and the inline writes).
- How the low-water service releases the flush's semaphore. The routine's own
  reading is not settled.
- What bit 16's waiter and enabler are, and what bit 20 of the flags does on the
  board. Both are software-side only so far.
- Whether VC3 register `0x1e` bit 0 gates a retrace message once per frame. A
  board with the bit clear and then set, observing the Hub's pending bit 17 each
  frame, would settle it.
- Reset effects and retention for HQ4 are unknown in every category: cold board
  reset, warm device reset, link reset and local HQ reset. Nothing here establishes
  what survives any of them. What the kernel does after a reset is in "Taking the board back after a crash or a lost manager" above: it writes everything again.
- The `0x130400` window carries the kernel's table-register writes, as described
  in [questions/README.md](../../questions/README.md). Whether it also carries a DMA
  source-mapping port, with its own framing, is not settled here.
- What the flow-control words `0x040068`, `0x040070` and `0x040078` do on the board, and which bits of each it keeps (see "Flow-control words"). Only the host-interface
  program's flow-control code or a data sheet would settle it.
- Whether the swap interrupt (bit 10) waits for a retrace, and whether `0x011020` shows the low-water or retrace source (see "Buffer swap command" and "Reading the source bits without their enables").
- The `0x020000` answer values for the flag-17 query are unknown. See
  [gl-commands.md](../opengl/gl-commands.md#queries-fences-and-transfers).
