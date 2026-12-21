# SGI Impact Graphics (GR4 / MGRAS) Reverse Engineering Project

This project reverse-engineers the historic **SGI Impact Graphics** (internal architecture name **MGRAS** / **Mardi Gras**, hardware designation **GR4**) subsystem.
The goal is documenting the architecture for the vintage SGI enthusiast and FPGA recreation communities.

---

## 1. Historical & Architectural Significance

Introduced in 1995 for the SGI Indigo2 (and later Octane), Impact Graphics was a landmark milestone in workstation 3D computer graphics:
- **First Desktop Hardware Texture Mapping**: Provided real-time trilinear mipmapped 2D and 3D texture mapping via dedicated Texture Engine (TE1) and Rambus Texture RAM (TRAM).
- **High-Performance Geometry Pipeline**: 1 or 2 Geometry Engine ASICs (GE11) delivering 480 MFLOPS per GE11, 960 for two (published peak, established: product guide, `devices/mgras/board-facts.md` fact 1) of dedicated floating-point coordinate transformations, lighting, and clipping.
- **Rambus RDRAM Framebuffer Architecture**: Interleaved Rambus DRAM accessed via two Pixel Processors (PP1) per Raster Engine: two on High IMPACT, four on Maximum IMPACT (established count, product guide; the per-RE split is inferred, fact 1 and the contradictions list), achieving unprecedented fill rates and bandwidth.
- **Complete Native OpenGL 1.1 Implementation**: The flagship hardware target for Silicon Graphics' advanced OpenGL capabilities.
- **Dual Display Subsystems**: High-resolution video timings driven by the VC3 Video Controller and true-color / multi-layer compositing via XMAP and CMAP RAMDACs.

Subsystem Configurations:
| Model | Board ID | GE11 Count | RE4 Count | TRAM Size | Color Depth | Typical Host |
|---|---|---|---|---|---|---|
| **Solid Impact (SI / SIO)** | GR4, product field 1 (inferred) | 1 GE11 | 1 RE4 | None | 24-bit RGB + Z | Indigo2 / Octane |
| **High Impact (HI / HIO)** | GR4 | 1 GE11 | 1 RE4 | 1 MB or 4 MB | 24-bit RGB + Z + Tex | Indigo2 / Octane |
| **Maximum Impact (MaxI / EMX)** | GR4 | 2 GE11 | 2 RE4 (dual RSS) | 1 TRAM; 4 with the option | 24-bit RGB + Z + Tex | Indigo2 / Octane |

Board ID grades. The kernel's board-information routine takes a one-engine, no-second-board path when the product field (bits 6:5 of the second board-version byte) reads 1; that a Solid board reports 1 is inferred, since no plain Solid board's byte is captured and captured Octane SI boards with texture report 2. The path is software expectation, read in the routine of the 6.5.0 graphics kernel object (sha256 `8369b6d4a250d395123793a8dd339bfa0f158caa32cbf218fdb76a904725c9d7`, `mgras_init.o`); the field position and value are in `devices/mgras/registers.toml` as the second board-version word. `MGRAS.h` records the below-3 test as the colormap revision, a voltage-margin rule for early pixel processors, not a product split. How board revision numbers map to products stays inferred (`questions/README.md`, entry 5).

---

## 2. Hardware Subsystems & ASICs

```
                         CPU Host Interface (GIO64 / XIO)
                                        │
                                        ▼
                             ┌──────────────────────┐
                             │      HQ3 / HQ4       │  Host Interface &
                             │    Command Engine    │  Command FIFO (CFIFO)
                             └──────────┬───────────┘
                                        │
                    ┌───────────────────┴───────────────────┐
                    ▼                                       ▼
         ┌─────────────────────┐                 ┌─────────────────────┐
         │     GE11 ASIC 0     │                 │   DCB Slow Bus      │
         │   Geometry Engine   │                 │ (0x1F060000 window) │
         └──────────┬──────────┘                 └──────────┬──────────┘
                    │                                       │
                    ▼                                       ├─► VC3 (Video / Cursor / DID)
         ┌─────────────────────┐                            ├─► CMAP0 / CMAP1 (CLUTs)
         │  Raster Subsystem   │                            ├─► DAC (Brooktree / ADV)
         │        (RSS)        │                            ├─► XMAP (PP1 Window Routing)
         ├─────────────────────┤                            └─► BDVERS / I2C / Corona
         │  RE4: Raster Engine │ Setup, span, line, z-test, blend, logic ops
         │  TE1: Texture Engine│ Mipmaps, 3D texturing, filtering, LOD
         │  PP1: Pixel Proc x2 │ Framebuffer RAMBUS (RDRAM) controllers
         └─────────────────────┘
```

DCB window address. The display-bus windows start 0x60000 above the board base (software expectation for that offset: the option probe's byte accesses at +0x62C08 and the board-version read at +0x62488 land in the device 11 and device 9 windows of the layout in `MGRAS.h`). The absolute address in the diagram, 0x1F060000, adds the Indigo2 slot base 0x1F000000 and is inferred.

### Major ASIC Roles:
1. **HQ3 / HQ4**: (the product guide names only HQ3; HQ4 is inferred as the Octane-side host interface, from the shipped geometry-microcode file names that carry `HQ4` and the Octane board-probe comments in `MGRAS.h`; no data sheet or guide names it) Host interface, privileged / user command FIFOs (`CFIFO`), direct raster bypass, DMA controller, microcode sequencer (`hq3.bin`), and Display Control Bus (`DCB`) master.
2. **GE11**: Geometry Engine microcoded vector processor (`ge11.bin`, `mgras_ge.hex`). Evaluates matrix stacks, lighting equations, primitive assembly, and feeds commands into the RSS.
3. **RE4 (Raster Engine 4)**: High-speed rasterization, edge walking, triangle setup, line generation, screen masks, scissors, window offsets, dithering, and logic ops.
4. **TE1 / TR1 (Texture Engine & Texture RAM controller)**: Bilinear and trilinear texture filtering, 3D textures, perspective correction, texture LOD calculation, and TETRAM memory management.
5. **PP1 (Pixel Processor 1)**: Memory interface to Rambus DRAM (RDRAM) and RAC cell, stencil/depth testing, blending, dithering, pixel packing/unpacking, and multi-buffer synchronization.
6. **VC3 (Video Controller 3)**: Master video timing generator, horizontal/vertical sync, cursor positioning/bitmap, and Display ID (DID) frame composition.
7. **CMAP, RAMDAC & XMAP**:
   - **XMAP (inside PP1s)**: Per-pixel Window ID (WID/DID) decoding, front/back buffer selection, overlay plane switching, and visual format routing (Color Index to CMAP vs raw RGB to DAC); contains no gamma tables.
   - **CMAP0 / CMAP1**: Dual 8K x 24-bit color lookup tables (CLUTs; 8192 entries software expectation by the diagnostic's 0-8191 range, the 24-bit width inferred; the count is in `devices/mgras/registers.toml`) translating Color Index and overlay pixels to 24-bit RGB.
   - **RAMDAC (ADV7162, inferred)**: Triple 10-bit DAC with video PLL (established: the Analog Devices ADV7160/ADV7162 data sheet, Rev. 0, 1995, lists speed grades of 220, 170 and 140 MHz maximum pixel clock, so 220 MHz is the fastest grade's rating, not a measurement of the boards; which grade the boards carry is unknown. Its identification register reads 79H on the ADV7162 and 76H on the ADV7160, page 27; the boards' software requires 0x79, so the DAC is identified as an ADV7162 by that match, inferred: no part marking is held; the diagnostic also accepts 0x76, the ADV7160, with a warning; no held source documents an ADV7161 and the name is dropped) and screen-wide 256x10-bit (software expectation: the PROM library's and the kernel's DAC initialisers write 256 ten-bit entries per colour through the gamma port, as the multi-channel option's loaders do, and the data sheet's palette is 256 x 30 bits) Global Gamma Look-Up Table (LUT) correcting all display pixels before analog output.

---

## 3. Project Binaries & Evidence

For licensing and clean-room reasons, proprietary SGI binaries are **not checked into source control** (the local `root/` tree is gitignored). Instead, users copy them from an authentic IRIX 6.5.0 distribution into `root/` following the checklist in [references/irix-files.md](references/irix-files.md).

The paths below are or contain relative symbolic links resolving into `root/`:

| Directory | Symlinked Files | Target in `root/` | DWARF Status |
|---|---|---|---|
| `software/kernel/` | 16 `.o` files (`mgras.o`, `mgras_init.o`, `mgras_dma.o`, `rrm.o`, `gfx.o`, etc.) | `root/var/sysgen/boot/` | **Full DWARF-2 debug symbols & relocations** |
| `software/opengl/` | `libGLcore.so`, `libGL.so` | `root/usr/gfx/arch/IP28GR432/` | **Full DWARF debug symbols** (62 MGRAS CUs) |
| `software/irisgl/` | `libgl.so`, `libfm.so` | `root/usr/gfx/arch/IGLOO32/`, `root/usr/lib32/` | **Full DWARF debug symbols** (159 CUs) |
| `software/xsgi/` | `impactpc.so`, `glx.so` | `root/usr/lib/X11/dyDDX/` | Stripped `.symtab`, **1,012 dynamic symbols** & internal clones |
| `tools/ge11dump` | `ge11dump` | `root/usr/gfx/MGRAS/` | Diagnostic and register dump utility |
| `software/ucode/` | `ge11.bin`, `hq3.bin`, `hq3.u`, `mgras_ge.hex`, etc. | `root/usr/gfx/ucode/` | ASIC Microcode binaries & listings |

---

## 4. Deliverables: The Hardware Headers

Our primary documentation output is a set of authoritative C header files mirroring the structure established in `gr2`. **The code is the document.** Each header sits in its unit's directory under `devices/`.

1. **`MGRAS.h`**: Overall memory map, GIO64 (`0x1F000000` and, for a second Indigo2 board, `0x1F400000`; software expectation, read from the board table in the IP22 and IP28 kernel objects and the PROMs, see [the second-board page](devices/mgras/indigo2-second-board.md)) and XIO widget windows, board identification, DCB register transaction decode, and common types (`gr4_reg32_t`).
2. **`HQ3.h`**: Host interface registers, privileged and user command FIFOs, interrupt management, DMA channels, microcode control, and DCB bus protocol.
3. **`GE11.h`**: Geometry Engine instruction formats, microcode layout, FIFO token definitions, primitive opcodes, matrix / vertex registers.
4. **`RE4.h`**: Raster Engine registers, triangle setup parameters, edge iterators, line drawing parameters, screen masks, clipping registers, and fill modes.
5. **`PP1.h`**: Pixel Processor registers, RDRAM / RAC memory mapping, pixel packing formats, logic ops, blend factors, stencil, and z-mode control.
6. **`TE1.h`**: Texture Engine registers, TETRAM layout, texture formats, mipmapping parameters, wrap/clamp modes, texture environments, and texture DMA.
7. **`VC3.h`**: Video Controller registers, video timing generators, cursor memory/positioning, DID table registers, and frame synchronization.
8. **`CMAP.h`**: Colormap palette registers (CMAP0/1), ADV7162 RAMDAC control and screen-wide 256x10-bit Global Gamma LUT, and PP1 XMAP per-pixel WID scanout routing.

**Hardware definitions.** The register, field, word and constant facts for the chips and boards live in `devices/<unit>/registers.toml`, one directory per unit: `re4`, `ge11`, `hq3`, `mgras`, `pp1`, `te1`, `vc3`, `cmap` and `xtalk`. Every item has a grade (one of the six ratings in section 7) and a source. `tools/config/defs-check.toml` holds the checks and the publication profile. `generated/` is generated from those files and is never edited by hand: `generated/c/` (C headers), `generated/rust/` (crate), `generated/python/`, `generated/json/`, `generated/xml/`, and `devices/<unit>/registers.md`, the published reference pages. To change a fact, edit `devices/<unit>/registers.toml`, run `retools/tools/defs/defs-gen`, then `retools/tools/defs/defs-check --build`. CI runs `retools/tools/defs/ci-check`.

---

## 5. Software Driver Headers

In addition to hardware ASIC headers, we generate local headers capturing internal driver structures:
- `software/kernel/include/mgras_kern.h`: Kernel driver structs (`mgras_info_t`, `mgras_data_t`, DMA ring buffers, ioctls).
- `software/opengl/include/glcore_mgras.h`: OpenGL driver state (`__glMgrasContext`, hardware state shadowing, vertex array dispatch).
- `software/xsgi/include/impact_ddx.h`: X11 DDX private structures, visuals, colormap groups, RRM (Rendering Resource Manager) bindings.
- `software/irisgl/include/igloo.h`: IrisGL emulation layer tokens, window state, and wrapper dispatch.

---

## 6. Reverse Engineering Toolchain & Pipeline

- **`dwarfdump`**: Native build of `references/code/libdwarf` (`references/code/libdwarf/build/src/bin/dwarfdump/dwarfdump`) capable of parsing SGI MIPS DWARF-2.
- **`mips-unknown-linux-gnu-`**: Cross-compilation and inspection toolchain (`objdump`, `readelf`, `nm`, `gcc`).
- **`m2c`**: Assembly-to-C decompiler configured for MIPS IDO C / N32 / 64-bit (`references/code/m2c/m2c.py`).
- **Extraction Scripts (`retools/tools/gr4/`)**: run from the repository root; they find this workspace from the current directory (or `--repo`). Run them in the build image: `retools/tools/re-run python3 retools/tools/gr4/NAME.py`.
  - `extract_libglcore_mgras.py`: Extracts OpenGL driver CUs, types, and functions.
  - `extract_impact_ddx.py`: Extracts X11 DDX symbols, GOT dispatch tables, and drawing operations.
  - `extract_irisgl.py`: Extracts "igloo" IrisGL layer types and translation calls.
  - `generate_gl_headers.py`: Generates the GL header set.
- **Shared tooling (`retools/`)**: the container definitions, wrappers (`retools/tools/re-run`), Ghidra scripts and processors, and extractors are the `retools/` submodule (sgi-retools). Shared tools are `retools/tools/NAME`, gr4's own are `retools/tools/gr4/NAME`; nothing else under `tools/` here links into it. `tools/config/` holds this repository's own data and config (`inventory-config.json`, `inventory-root.sha256`, `leak-allow.txt`, `defs-check.toml`, `binaries_manifest.json`). `tools/ghidra/processors/ge11` is a link into `retools/ghidra/processors/ge11` so the Ghidra tests run by that workspace path. The leak, claim and copy checks are no longer part of the shared tooling. `tools/setup-clone.sh` prepares a fresh clone.
- **Ghidra (`tools/ghidra/`, entry point [tools/ghidra/README.md](tools/ghidra/README.md))**:
  - `retools/ghidra/scripts/`: the shared headless scripts for IRIX MIPS binaries (`IrixGp`, `IrixJumpTables`, `FindWindowStores`, `DumpCallEdges`, `ApplyStruct`, `DecompileFunctions`) and [their guide](retools/ghidra/scripts/README.md): when to use Ghidra rather than `m2c`, and what each tool gets wrong. Run `IrixGp.java` and `IrixJumpTables.java` before trusting any switch or global in Ghidra's output.
  - `tools/ghidra/processors/ge11/`: a processor module for GE11 microcode. It loads `mgras_ge*.u`, `mgras_ge*.hex`, `ge11*.bin` and the 6.5.7 diagnostic program, decompiles routines, and labels source modules, `mgras_geif.u` entries and diagnostic labels. Words that come without their decoded records go through `data/ge11_decode.tsv` (`tools/ge11_decode.py`). The instruction word itself is in `GE11.h`.

---

## 7. Published Documents

Grades in this project's documents are the six ratings the other RE repositories and the QEMU manual pages use. **Established**: a published SGI or vendor document states it, cited by document and page, or an identified hardware measurement. **Observed**: what a capture or dump from real hardware shows, for that machine only. **Software expectation**: read from a shipped binary, the public IRIX source, a public driver or a diagnostic transcript, or seen when such software runs; it says what the software does, not what the board does. **Inferred**: follows from other facts by stated reasoning. A third-party page quoting SGI text, or a report by another repository, is second-hand and is rated inferred, with its source cited and named as second-hand. **Approximation**: a simplification with its limit stated. **Unknown**: not derived; [questions/README.md](questions/README.md) says what would settle it.

Every published SGI document, white paper and public web page found that bears on IMPACT is stored in full under `references/documents/`, with its SHA-256 and source URL in [references/documents/INDEX.md](references/documents/INDEX.md) (`sha256sum -c SHA256SUMS` verifies the set). Facts taken from them, each labelled with a grade from the legend above and cited by page, are in [devices/mgras/board-facts.md](devices/mgras/board-facts.md). Cite a document by its file name and printed page. What the headers still mark unknown, and what would settle each, is kept in [questions/README.md](questions/README.md). No register-level manual for any IMPACT chip has been found; chip behaviour still comes from the binaries and source in sections 3 and 6.

---

## Evidence order

For a register or behaviour fact, take it from the highest source that states it and grade it by that source:

1. IRIX source (public `irix-657m-src` tree): read it, write the fact in your own words, use its names, never copy source text or name its files. A fact it defines is `software expectation`. The rules: `retools/docs/irix-source.md`. A part name that a shipped binary itself carries (a microcode module in a shipped `.u` listing, a symbol, a section) may be written as that bare name, without extension or directory; the source file or build path around it, and the C source file names and build paths that DWARF and compiler command lines carry, may not.
2. Shipped binaries (PROMs, kernels, libraries): confirm the source matches what shipped, and the release differences (6.5.7 source, 6.5.22 and 6.5.30 binaries).
3. Public Linux, OpenBSD and NetBSD headers and drivers: `software expectation` once the IRIX source confirms them.
4. Published SGI and vendor manuals.
5. Notes from other projects (Origami datasheets, QEMU manual pages, emulator code): may confirm or contradict, never supply a fact. A fact resting only on one stays `unknown`, with the note named.

Reset values: `software expectation` when the source states a power-on default or PROM code relies on a reset state; `inferred` when the PROM depends on a value before its first write (cite the PROM address); a read after firmware initialisation is not a reset value and can only rule values out; otherwise `unknown`. A physical hardware read is a last resort, needs the repository owner's approval, and counts as a reset value only for a register firmware provably never writes. Emulator runs are model behaviour, never hardware evidence.

Full text and the checks that enforce it: `retools/tools/README-analysis.md#evidence-order`.

## Inventory status

- Never edit anything under `generated/inventory/`, nor the `re-status:` block of `README.md`. They are generated. Fix the page or header, then regenerate.
- Before pushing a change to a page or header, run `retools/tools/re-run python3 retools/tools/inventory.py status` (no `root/` needed) and commit what it changes in the same commit as the page.
- Rebuild the checklist with `retools/tools/re-run python3 retools/tools/inventory.py checklist` (needs `root/`) only when `inventory.py checklist --check` says it is stale: you changed the binaries, the inventory config, a header or table the config names, a family block's pattern, or retools' `inventory.py`. Commit the rebuilt files with that change.
- To do: no entry explains the row, or an entry only names it. Partial: an entry says where it is but not what it does. Done: an entry states its role and effect with a derivation of its own, or says no shipped software depends on it.
- The README block is produced by `inventory.py status` from `generated/inventory/summary.json`, between `<!-- re-status:begin -->` and `<!-- re-status:end -->`. If a README has no markers, status inserts them after the first paragraph.
- When CI fails the status check: run `inventory.py status` locally and commit the result. If it says the checklist is stale, run `inventory.py checklist --check` to see which part changed and rebuild the checklist. A sibling pinned at a commit with no `roles.json` is skipped and named in the README; once that sibling has landed one, run `inventory.py status --update-pins` to turn the cross-check on. Never rebase around a generated file: take either side and regenerate.

## Where new work goes

There is no `evidence/` directory. File each page by what it is about:

- `devices/<chip>/`, `platforms/<board>/`, `formats/<name>/`, `software/<area>/`: a note about one device, platform,
  format or software component.
- `<subject>/readings/<binary>.md`: per-routine readings of one binary, filed under the subject it explains (a driver
  object under its chip, a kernel object under `software/kernel/<platform>/`). `retools/tools/reading_round.py` files
  its entries there; `tools/config/readings-subjects.json` says which subject a binary belongs to.
- `references/`: what we hold and cite: binary, PROM and firmware lists with checksums, scope lists, source lists.
  Code submodules stay under `references/code/`.
- `generated/`: tool output that is regenerated and never hand-edited (`generated/inventory/`, diff tables, symbol
  tables, register output).
- `COVERAGE.md` at the root: progress tallies. The inventory block in it is rewritten by `retools/tools/inventory.py`.
- `questions/`: open questions.

`retools/tools/defs/ci-check` fails when an `evidence/` directory comes back.
