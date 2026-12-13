# ge11

Geometry Engine 11 (GE11) Vector Floating-Point Processor for SGI Impact (GR4).

Geometry engine control registers of the Impact graphics subsystem. Other names it goes by: GE11 (the chip), GE (the diagnostics' and drivers' short form), geometry engine, `ge11.bin` and `mgras_ge*.u` (its microcode), "Geometry Engine ASIC" in the OCTANE Technical Report.

Source: driver and diagnostic readings.

[GE11.h](GE11.h) is the commented C description of the chip; the values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

## Where the chip and unit names come from

The chip and unit names an emulator would use have a public basis. Each row names the source and what it supports; the unit names from the IRIX source are the real names, so use them.

| Name | Basis | Grade |
|---|---|---|
| HQ3, GE11, RE4, TE, PP1 as the five chips of Indigo2 IMPACT, with gate counts | Indigo2 IMPACT Product Guide, September 1996, PDF pp. 4-5 ([board-facts.md fact 1](../mgras/board-facts.md)) | established |
| HQ4, GE11, RE4, TE1, PP1, TRAM, CMAP, VC3 as the Octane chips, with counts per board | OCTANE Technical Report, Table 4.1 (PDF p. 69) and sections 4.2.1 to 4.2.5 (printed pp. 4-6 to 4-8) | established |
| GE11 holds three SIMD floating-point and integer cores, a command FIFO, address and data register files and several internal FIFOs, with SSRAM for data and microcode; two or more engines run MIMD | OCTANE Technical Report section 4.2.2, printed p. 4-7 | established |
| HQ4 as the bus interface, load balancer by GE command FIFO fill, microcode sequencer, and display-list and texture DMA engine | OCTANE Technical Report section 4.2.1, printed pp. 4-6 and 4-7 | established |
| GE11 unit names: command processor and sequencer (`SQ`), special registers, `AALU`, `WRAM`, `CRAM`, `ERAM` and the microcode RAM, address registers (`AREG`) and data registers (`DREG`) of each core, the FPU and its staging registers, the conversion and merging unit, the command FIFO and the output FIFOs, the synchronising FIFO | the GE11 section of IRIX source's graphics diagnostic specification and test programs (test names `GE11_SQ`, `GE11_AALU`, `GE11_wram`, `GE11_cram`, `GE11_eram`, `GE11_AREG`, `GE11_DREG`, `GE11_FPU`, `GE11_CM`, `GE11_OFIFO`, `GE11_CFIFO`) | established as names; the source does not expand `AALU`, `WRAM` or `CRAM` |
| Engine program module names (`entry`, `glmodes`, `miscl`, `select`, `feedback` and the rest) and host-interface module names (`hq3pnts`, `hq3matrix` and the rest) | the module names the shipped listings carry | established as the listings' names, not a published unit list |

The unit names in `GE11.h` that come from neither the two public documents nor the IRIX source diagnostics are ours and are marked as such there. The unit list in the OCTANE Technical Report is the complete public description of the chip's structure; no data sheet for the GE11, HQ3 or HQ4 is held.

## More in this directory

- [GE11 geometry tokens: the path from the host to the geometry engine](geometry-tokens.md)
- [IMPACT microcode files: names, hashes, formats and the load sequence](../../software/ucode/microcode-files.md)
- [GE11 microcode word: what the shipped images show](program-format.md)
- [GE11 vertex, colour, normal and texture-coordinate tokens](vertex-token-path.md) (how tokens 0x00 to 0x08 reach the engine)
- [GE11 output window and the raster register stream](ge-to-re-stream.md) (which window addresses name which raster register)

## Used by

- [gr4 ioctl request statements](../../software/kernel/ioctl-requests.md)
- [MGRAS GL command stream](../../software/opengl/gl-commands.md)
