# ge11

Geometry Engine 11 (GE11) Vector Floating-Point Processor for SGI Impact (GR4).

Geometry engine control registers of the Impact graphics subsystem. Other names it goes by: GE11 (the chip), GE (the diagnostics' and drivers' short form), geometry engine, `ge11.bin` and `mgras_ge*.u` (its microcode), "Geometry Engine ASIC" in the OCTANE Technical Report.

Source: driver and diagnostic readings.

Also searched as: GE11, GE, GE11 ASIC, GE11_HQ4, geometry processor, `MgrasEramRead`, `MgrasEramWrite`, `ge11dump`, `MGRAS_GE11_CONFIG`, geometry engine, Geometry Engine ASIC, `ge11.bin`, `ge11_revB.bin`, `ge11_revB_HQ4.bin`, `mgras_ge*.u`, `ge.hex`, ERAM, SSRAM, vector floating-point processor, MG10, MG21, `gevers_ucode`.

[GE11.h](GE11.h) is the commented C description of the chip; the values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

## Where the chip and unit names come from

The chip and unit names an emulator would use have a public basis. Each row names the source and what it supports; the unit names from the IRIX source are the real names, so use them.

| Name | Basis | Grade |
|---|---|---|
| HQ3, GE11, RE4, TE, PP1 as the five chips of Indigo2 IMPACT, with gate counts | Indigo2 IMPACT Product Guide, September 1996, PDF pp. 4-5 ([board-facts.md fact 1](../mgras/board-facts.md)) | established |
| HQ4, GE11, RE4, TE1, PP1, TRAM, CMAP, VC3 as the Octane chips, with counts per board | OCTANE Technical Report, Table 4.1 (PDF p. 69) and sections 4.2.1 to 4.2.5 (printed pp. 4-6 to 4-8) | established |
| GE11 holds three SIMD floating-point and integer cores, a command FIFO, address and data register files and several internal FIFOs, with SSRAM for data and microcode; the cores offer a dual-threaded interface to the microcode logic (so two threads per output FIFO, matching the three FIFOs by two threads of status words); two or more engines run MIMD | OCTANE Technical Report section 4.2.2, printed p. 4-7 | established |
| HQ4 as the bus interface, load balancer by GE command FIFO fill, microcode sequencer, and display-list and texture DMA engine | OCTANE Technical Report section 4.2.1, printed pp. 4-6 and 4-7 | established |
| GE11 unit names: command processor and sequencer (`SQ`), special registers, `AALU`, `WRAM`, `CRAM`, `ERAM` and the microcode RAM, address registers (`AREG`) and data registers (`DREG`) of each core, the FPU and its staging registers, the conversion and merging unit, the command FIFO and the output FIFOs, the synchronising FIFO | the GE11 section of IRIX source's graphics diagnostic specification and test programs (test names `GE11_SQ`, `GE11_AALU`, `GE11_wram`, `GE11_cram`, `GE11_eram`, `GE11_AREG`, `GE11_DREG`, `GE11_FPU`, `GE11_CM`, `GE11_OFIFO`, `GE11_CFIFO`) | established as names; the source does not expand `AALU`, `WRAM` or `CRAM` |
| Engine program module names (`entry`, `glmodes`, `miscl`, `select`, `feedback` and the rest) and host-interface module names (`hq3pnts`, `hq3matrix` and the rest) | the module names the shipped listings carry | established as the listings' names, not a published unit list |

The unit names in `GE11.h` that come from neither the two public documents nor the IRIX source diagnostics are ours and are marked as such there. The unit list in the OCTANE Technical Report is the complete public description of the chip's structure; no data sheet for the GE11, HQ3 or HQ4 is held.

## The diagnostic's pass and fail words

[GE11.h](GE11.h) leaves the production program's pass and fail report words **unknown**. The Octane stand-alone diagnostic has its own
convention: its host code reads one word back from the engine and compares it with `0xcafe` for pass and `0xbaadcafe` for fail (IRIX 6.5.7
diagnostic constants, established). The fail word has the same value as the fill word of unused program lines
(`UCODE_FILL_WORD`, [registers.md](registers.md)); that is a coincidence of constants as far as the files show, and it is no evidence that the
production program reports `0xbaadcafe`. `0xcafe` appears nowhere else in this repository.

The kernel's load and check path reads no pass or fail word from the production program. Its checks are the read-back of the downloaded image through the engine's diagnostic ports (a mismatch count) and, on a board with no revision yet, the revision probe program's single report word ([the geometry engine program, established](../../software/kernel/microcode-download.md#the-geometry-engine-program-established)); once the production program is started nothing in that routine reads the engine again. Established for that routine in the 6.5.0 and 6.5.30 kernel objects. So no software-visible pass or fail word exists for the production program to report. Whether it reports one for its own use is unknown; a trace of the engine's output FIFO after start-up would settle it.

## More in this directory

- [GE11 program image: container, records and listing](image-container.md) (file layout, the 12-byte record, engines per board, conflicts with GE11.h)
- [GE11 external memory, context slots and two-engine transfers](eram-and-two-engines.md)
- [GE11 pixel program routines and state words](pixel-program-and-state-words.md)
- [GE11 geometry tokens: the path from the host to the geometry engine](geometry-tokens.md)
- [IMPACT microcode files: names, hashes, formats and the load sequence](../../software/ucode/microcode-files.md)
- [GE11 microcode word: what the shipped images show](program-format.md)
- [GE11 vertex, colour, normal and texture-coordinate tokens](vertex-token-path.md) (how tokens 0x00 to 0x08 reach the engine)
- [GE11 output window and the raster register stream](ge-to-re-stream.md) (which window addresses name which raster register)
- Readings: [the kernel token senders](readings/mgras.a.md), [the GL library routines and entry stubs](readings/libGLcore.so.md), [the shipped program files](readings/ge11-program-files.md), [the dump program](readings/usr-gfx-MGRAS-HQ3-ge11dump.HQ3.md)

## Used by

- [gr4 ioctl request statements](../../software/kernel/ioctl-requests.md)
- [MGRAS GL command stream](../../software/opengl/gl-commands.md)

## The dump program's two ioctls

`ge11dump` brackets its reads of the engine with these; the code is read in
[its routines](readings/usr-gfx-MGRAS-HQ3-ge11dump.HQ3.md).

| ioctl | What it asks |
|---|---|
| ioctl `0x6d670007` | **Established.** Claims the board for the dump program: the program sends it at 0x409218 with a null argument, and the 6.5.22 IP30 kernel's handler returns 0 at 0x5928 having done nothing |
| ioctl `0x6d670008` | **Established.** Releases that claim: sent at 0x40914c with a null argument, and the same handler branches from 0x56f0 to its return of 0, so no lock or state is involved |

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Control registers](registers.md#registers); the commented layout is [GE11.h](GE11.h). The offsets in the table are register indexes, not host addresses: the engine's control block is reached only through its diagnostic address and data ports ([where the block sits](image-container.md#conflicts-with-the-older-reading-in-ge11h)), and the engine address of a register is `0x40000 + 4 * (index - 0xd000)`, so index `0xd004` (`diag_select`) is address `0x40010` and `0xd00e` (`ofifo_control`) is `0x40038`. Established: the standalone diagnostic's own register list gives all fifteen engine addresses, `0x40000` to `0x40038` in steps of 4, in the same order as the indexes here, so the formula holds for every control register, not only the two the loader stores to. That diagnostic also starts the engine by writing 1 to the register at `0x40000` (`exec_control` bit 0, `go`) and reads it back with a six-bit mask (`0x3f`), so bits 7 and 6 (`reset`, `single_step`) lie outside what it exercises; it names bit 4 as a microcode latency flag but never uses it, and bit 5 (`breakpoint_enable`) is unnamed there, so the meanings of bits 7 to 4 stay inferred from GE11.h. The diagnostic's mask for the breakpoint register is 18 bits, for `ucode_error` 20 bits. The `0xd000` index base is this repository's own numbering for [registers.toml](registers.toml), so that an index is not mistaken for a host address; no shipped software uses it |
| reset values | Unknown: the Reset column in [registers.md](registers.md) is unknown for every control register and no read before the first write is held; would be settled by a read of the control block on a cold board or the diagnostic's first access trace. Searched the OCTANE Technical Report (section 4.2, PDF pages 73 to 76) and the Octane IDE Reference Guide (chapters 7 and 8, appendix A, PDF pages 36 to 54); neither states it. |
| bring-up sequence | [The geometry engine program, established](../../software/kernel/microcode-download.md#the-geometry-engine-program-established) and [the image format](image-container.md#the-container-infinitereality-image) |
| interrupts | [Interrupt sources](../../software/kernel/hq4-host-interface.md#interrupt-sources): the board's interrupts all come from the host interface, and none of the nine sources names the geometry engine. The engine's own error latch (`ucode_error` in [registers.md](registers.md#register-ucode_error)) is polled by the diagnostics |
| DMA and descriptor formats | [Section and record layout, push of the image words](image-container.md#the-container-infinitereality-image); the engine itself has no bus master, words reach it through the host interface ([how the words reach the engine](vertex-token-path.md#how-the-words-reach-the-engine)). The kernel moves engine external memory to and from the host through the board's DMA descriptor registers ([ERAM transfers](readings/mgras.a.md#eram-transfers)), and switches contexts with a save program and 63 words ([context switch](readings/mgras.a.md#context-switch)) |
| byte order | [Record and 72-bit word](image-container.md#the-record-and-the-72-bit-word): three big-endian 32-bit words, least significant first, pushed verbatim |
| error behaviour | Unknown: what the `ucode_error` latch reports (the diagnostic only dumps it, with a 20-bit mask, and tests none of its bits) and how a faulting program ends; would be settled by a trace of the latch while a deliberately bad program runs, or a published register description. The OCTANE Technical Report describes the engine only in section 4.2.2 (PDF page 74) and says nothing of faults; the Octane IDE guide's only GE11 failure text is the sample in appendix A.2.2 (PDF page 54), a diagnostic ALU test failure reported as error code `GEE008`, not the latch. |
| timing and ordering | [Per-engine transfers: order alone selects the engine](eram-and-two-engines.md#the-kernel-repeats-each-transfer-once-per-engine); delay-slot counts are inferred in [GE11.h](GE11.h) and the control-flow reading is in [program-format.md](program-format.md#control-flow) |
| revision differences | [Which image each board and revision takes](../../software/kernel/microcode-download.md#which-file-established) and [engines per board](image-container.md#engines-per-board) |
| software expectations | [Kernel tokens and the geometry-engine addresses they reach](geometry-tokens.md#kernel-tokens-and-the-geometry-engine-addresses-they-reach) |
| pixel formats and arithmetic | Unknown: the arithmetic of the engine's instructions (which operation each opcode performs); would be settled by an operand-level trace of one module with a known answer, or an instruction-set description ([what the images show](program-format.md#unknown-and-out-of-scope)). The IRIX 6.5.7 standalone diagnostic also carries a geometry-engine test program and a list of words it expects back, a known-answer set not yet decoded against the instruction word; decoding it would settle part of this without a board. What is known: [the pixel program routines](pixel-program-and-state-words.md#pixel-program-routines) |
| algorithms | [What the geometry program does for each class of GL command](geometry-tokens.md#what-the-geometry-program-does-for-each-class-of-gl-command) and [the state words behind queries](pixel-program-and-state-words.md#state-words-behind-queries) |
| errata and driver workarounds | Unknown: none found. The IRIX 6.5.7 standalone diagnostic's geometry-engine tests and download source, the library's download routine and the diagnostic design notes name no workaround for the chip, and no IRIX graphics release notes are held in the Library; would be settled by an errata sheet or the release notes for the graphics software. Also searched the OCTANE Technical Report (section 4.2) and the Octane IDE Reference Guide (chapters 7, 8, appendix A). |
| board wiring | [Engines per board](image-container.md#engines-per-board); no pin or GPIO assignment is visible to software |

Checklist: complete

## Cold read

Last read at ef5955ff4840 on 2026-12-28: 4 gaps fixed (the kernel's ERAM transfer descriptors, the context-switch word count and register offsets on each build, the query offsets on Indigo2 and Octane, and what the dump program's ioctls do), 4 hardware-only, 1 open to further analysis, 4 model approximations listed below.

Hardware-only:

- Control register reset values.
- What the `ucode_error` latch reports and how a faulting program ends.
- Which engine of a two-engine board answers each of two identical transfers.
- Whether token `0x00` dispatches to the reset entry or runs through the vertex-path vectors.

Open to analysis: the instruction arithmetic, which a model that runs the program would need.

Model approximations:

- The model never runs the GE11 program; it draws from the client's command words as OpenGL specifies.
- The engine's control registers are not modelled; data-port writes outside a program download are dropped.
- Program read-back returns the stored download words in pairs.
- Load balancing between two geometry engines is not modelled.
